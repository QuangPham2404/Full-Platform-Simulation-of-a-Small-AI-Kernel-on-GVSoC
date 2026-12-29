"""End-to-end verification of attention.c against attention_ref.py.

Generates deterministic data, builds and runs both programs over the full KV-head
sweep, and compares every output and valid KV cache. Exits 0 only if the complete
set of checks passes. Run with:  .venv/bin/python test_attention.py

Design: ATTENTION_IMPLEMENTATION_PLAN.md, Section 6. File formats: README.md.
"""

import csv
import hashlib
import platform
import shutil
import subprocess
import sys
import uuid
from pathlib import Path

import numpy as np
import torch

# Fixed parameters for the current experiment. They are written to config.txt,
# which both programs check against their own configuration.
BATCH_SIZE = 1
D_MODEL = 2048
D_HEAD = 64
N_Q_HEAD = 32
INITIAL_TOKEN_NUM = 128
DECODING_STEP_NUM = 5
KV_HEAD_SWEEP = (1, 2, 4, 8, 16, 32)

# Synthetic data: inputs ~ N(0, 1), weights ~ N(0, 1 / fan_in)
SEED = 42

# Element-wise acceptance: |C - ref| <= ATOL + RTOL * |ref|
RTOL = 1e-4
ATOL = 1e-5

PHASES = ["prefill"] + [f"decode{i}" for i in range(DECODING_STEP_NUM)]
TENSORS = ("y", "k", "v")

ROOT = Path(__file__).resolve().parent
DATA_DIR = ROOT / "test_data"
RESULTS_DIR = DATA_DIR / "results"


def token_count(phase):
    return INITIAL_TOKEN_NUM if phase == "prefill" else 1


# --------------------------------------------------------------------------
# Data generation
# --------------------------------------------------------------------------

def generate_data():
    """Create a fresh data set; return its run id and the SHA-256 of its contents."""
    # Removing everything first means old outputs can never be compared.
    shutil.rmtree(DATA_DIR, ignore_errors=True)
    for name in ("inputs", "weights", "results"):
        (DATA_DIR / name).mkdir(parents=True)

    rng = np.random.default_rng(SEED)
    digest = hashlib.sha256()

    def save_normal(name, shape, std):
        data = (rng.standard_normal(shape, dtype=np.float32) * np.float32(std)).astype("<f4")
        data.tofile(DATA_DIR / name)
        digest.update(data.tobytes())

    for phase in PHASES:
        save_normal(f"inputs/x_{phase}.f32", (token_count(phase), D_MODEL), 1.0)

    q_dim = N_Q_HEAD * D_HEAD
    save_normal("weights/w_q.f32", (D_MODEL, q_dim), D_MODEL**-0.5)
    save_normal("weights/w_o.f32", (q_dim, D_MODEL), q_dim**-0.5)
    for n_kv_head in KV_HEAD_SWEEP:
        for name in ("w_k", "w_v"):
            save_normal(f"weights/{name}_kv{n_kv_head}.f32",
                        (D_MODEL, n_kv_head * D_HEAD), D_MODEL**-0.5)

    run_id = uuid.uuid4().hex
    config = {
        "run_id": run_id,
        "dtype": "float32",
        "byte_order": "little",
        "batch_size": BATCH_SIZE,
        "d_model": D_MODEL,
        "d_head": D_HEAD,
        "n_q_head": N_Q_HEAD,
        "initial_token_num": INITIAL_TOKEN_NUM,
        "decoding_step_num": DECODING_STEP_NUM,
        "kv_head_sweep": ",".join(map(str, KV_HEAD_SWEEP)),
        "seed": SEED,
        "generator": "numpy.random.default_rng, standard_normal float32",
        "input_distribution": "normal mean=0 std=1",
        "weight_distribution": "normal mean=0 std=1/sqrt(fan_in)",
    }
    text = "".join(f"{key} {value}\n" for key, value in config.items())
    (DATA_DIR / "config.txt").write_text(text)
    return run_id, digest.hexdigest()


# --------------------------------------------------------------------------
# Execution
# --------------------------------------------------------------------------

def run(command, log):
    """Run a command, keep its output in the results directory, stop on failure."""
    print("$", " ".join(command), flush=True)
    result = subprocess.run(command, cwd=ROOT, text=True,
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    (RESULTS_DIR / log).write_text(result.stdout)
    if result.returncode != 0:
        print(result.stdout)
        sys.exit(f"FAIL: exit status {result.returncode} from: {' '.join(command)}")


def describe_environment(data_sha256):
    def first_line(*command):
        return subprocess.run(command, capture_output=True, text=True).stdout.split("\n")[0]

    libraries = subprocess.run(["ldd", str(ROOT / "attention")],
                               capture_output=True, text=True).stdout
    blas = [line.split("=>")[1].split()[0] for line in libraries.splitlines()
            if "blas" in line and "/" in line]
    return "\n".join([
        f"platform      {platform.platform()}",
        f"compiler      {first_line('gcc', '--version')}",
        f"CBLAS         {', '.join(Path(path).resolve().name for path in blas) or 'unknown'}",
        f"python        {platform.python_version()}, torch {torch.__version__}, "
        f"numpy {np.__version__}",
        f"seed          {SEED}",
        f"data sha256   {data_sha256}",
        f"tolerances    rtol={RTOL:g} atol={ATOL:g}",
    ])


# --------------------------------------------------------------------------
# Comparison
# --------------------------------------------------------------------------

def load_output(directory, run_id, n_kv_head, phase, tensor):
    """Load one artifact after checking its metadata, size and finiteness."""
    cache_len = INITIAL_TOKEN_NUM + PHASES.index(phase)
    y_shape = (token_count(phase), D_MODEL)
    kv_shape = (n_kv_head, cache_len, D_HEAD)
    expected = {
        "run_id": run_id,
        "phase": phase,
        "n_kv_head": str(n_kv_head),
        "cache_len": str(cache_len),
        "y_shape": ",".join(map(str, y_shape)),
        "kv_shape": ",".join(map(str, kv_shape)),
    }
    lines = (directory / f"{phase}_meta.txt").read_text().splitlines()
    meta = dict(line.split(" ", 1) for line in lines)
    if meta != expected:
        raise ValueError(f"{directory.parent.name} metadata {meta}, expected {expected}")

    data = np.fromfile(directory / f"{phase}_{tensor}.f32", dtype="<f4")
    data = data.reshape(y_shape if tensor == "y" else kv_shape)
    if not np.isfinite(data).all():
        raise ValueError(f"{directory.parent.name} contains non-finite values")
    return torch.from_numpy(data).double()  # evaluate the errors in FP64


def compare(run_id, n_kv_head, phase, tensor):
    """Return one result row for a C/reference tensor pair."""
    row = {"n_kv_head": n_kv_head, "phase": phase, "tensor": tensor, "shape": "",
           "max_abs_error": "", "rel_l2_error": "", "tolerance_used": "",
           "passed": False, "problem": ""}
    try:
        c = load_output(DATA_DIR / f"c_outputs/kv{n_kv_head}", run_id, n_kv_head, phase, tensor)
        ref = load_output(DATA_DIR / f"reference_outputs/kv{n_kv_head}", run_id, n_kv_head,
                          phase, tensor)
    except (OSError, ValueError) as error:
        row["problem"] = str(error)
        return row

    error = (c - ref).abs()
    error_norm, ref_norm = torch.linalg.norm(c - ref).item(), torch.linalg.norm(ref).item()
    if ref_norm > 0:
        rel_l2 = error_norm / ref_norm
    else:
        rel_l2 = 0.0 if error_norm == 0 else float("inf")

    row["shape"] = "x".join(map(str, c.shape))
    row["max_abs_error"] = error.max().item()
    row["rel_l2_error"] = rel_l2
    # Largest fraction of the allowed element-wise error; above 1 is a failure
    row["tolerance_used"] = (error / (ATOL + RTOL * ref.abs())).max().item()
    row["passed"] = torch.allclose(c, ref, rtol=RTOL, atol=ATOL, equal_nan=False)
    if not row["passed"]:
        row["problem"] = "outside tolerance"
    return row


def summarize(rows):
    """Worst result per configuration and tensor; every row must pass on its own."""
    lines = [f"{'KV heads':>8} {'tensor':>6} {'passed':>7} {'max abs error':>14} "
             f"{'max rel L2':>11} {'tolerance used':>15}"]
    for n_kv_head in KV_HEAD_SWEEP:
        for tensor in TENSORS:
            group = [r for r in rows if (r["n_kv_head"], r["tensor"]) == (n_kv_head, tensor)]
            valid = [r for r in group if r["shape"]]

            def worst(key):
                return max((r[key] for r in valid), default=float("nan"))

            passed = f"{sum(r['passed'] for r in group)}/{len(group)}"
            lines.append(f"{n_kv_head:>8} {tensor.upper():>6} {passed:>7} "
                         f"{worst('max_abs_error'):>14.3e} {worst('rel_l2_error'):>11.3e} "
                         f"{worst('tolerance_used'):>14.1%}")
    return "\n".join(lines)


def main():
    run_id, data_sha256 = generate_data()
    run(["make", "-B", "attention"], "build.log")
    run(["./attention", str(DATA_DIR)], "c_run.log")
    run([sys.executable, "attention_ref.py", str(DATA_DIR)], "reference_run.log")

    rows = [compare(run_id, n_kv_head, phase, tensor)
            for n_kv_head in KV_HEAD_SWEEP for phase in PHASES for tensor in TENSORS]
    with open(RESULTS_DIR / "comparisons.csv", "w", newline="") as file:
        writer = csv.DictWriter(file, fieldnames=rows[0].keys())
        writer.writeheader()
        writer.writerows(rows)

    outputs = [r["passed"] for r in rows if r["tensor"] == "y"]
    caches = [r["passed"] for r in rows if r["tensor"] != "y"]
    failures = [f"FAILED kv{r['n_kv_head']} {r['phase']} {r['tensor'].upper()}: {r['problem']}"
                for r in rows if not r["passed"]]
    report = "\n".join([
        describe_environment(data_sha256), "", summarize(rows), "", *failures,
        f"outputs {sum(outputs)}/{len(outputs)}, K/V caches {sum(caches)}/{len(caches)}",
        "FAIL" if failures else "PASS",
    ])
    (RESULTS_DIR / "report.txt").write_text(report + "\n")
    print("\n" + report)
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
