"""Independent PyTorch reference for the attention sublayer in attention.c.

Every phase recomputes the full causal sublayer over all tokens seen so far with
F.linear and scaled_dot_product_attention; there is no KV cache. Only the rows
produced by the C program in that phase are saved, together with the freshly
projected keys and values of the whole prefix.

Design: ATTENTION_IMPLEMENTATION_PLAN.md, Section 5. File formats: README.md.
"""

import argparse
import math
import sys
from pathlib import Path

import numpy as np
import torch
import torch.nn.functional as F

# Fixed parameters for the current experiment (must match attention.c)
BATCH_SIZE = 1
D_MODEL = 2048
D_HEAD = 64
N_Q_HEAD = 32
INITIAL_TOKEN_NUM = 128
DECODING_STEP_NUM = 5
KV_HEAD_SWEEP = (1, 2, 4, 8, 16, 32)

PHASES = ["prefill"] + [f"decode{i}" for i in range(DECODING_STEP_NUM)]


def read_key_values(path):
    """Read a text file with one "key value" pair per line."""
    lines = path.read_text().splitlines()
    return dict(line.split(" ", 1) for line in lines if line)


def check_data_config(config):
    """Require the data set to have been generated for this configuration."""
    expected = {
        "dtype": "float32",
        "byte_order": "little",
        "batch_size": str(BATCH_SIZE),
        "d_model": str(D_MODEL),
        "d_head": str(D_HEAD),
        "n_q_head": str(N_Q_HEAD),
        "initial_token_num": str(INITIAL_TOKEN_NUM),
        "decoding_step_num": str(DECODING_STEP_NUM),
        "kv_head_sweep": ",".join(map(str, KV_HEAD_SWEEP)),
    }
    for key, value in expected.items():
        if config.get(key) != value:
            sys.exit(f"configuration mismatch: {key} is {config.get(key)!r}, expected {value!r}")


def load_tensor(path, *shape):
    """Load a raw FP32 file; reshape fails if the size does not match."""
    return torch.from_numpy(np.fromfile(path, dtype="<f4").reshape(shape))


def save_tensor(path, tensor):
    tensor.contiguous().numpy().astype("<f4").tofile(path)


def attention_reference(x, w_q, w_k, w_v, w_o, n_kv_head):
    """Full causal sublayer: x [T, D] -> y [T, D], keys and values [G, T, d]."""
    token_num = x.shape[0]

    def project_heads(weight, n_head):
        # F.linear stores weights as [output, input], hence the transpose.
        projected = F.linear(x, weight.T, bias=None)
        return projected.reshape(BATCH_SIZE, token_num, n_head, D_HEAD).transpose(1, 2)

    q = project_heads(w_q, N_Q_HEAD)  # [1, H, T, d]
    k = project_heads(w_k, n_kv_head)  # [1, G, T, d]
    v = project_heads(w_v, n_kv_head)

    heads = F.scaled_dot_product_attention(
        q, k, v,
        dropout_p=0.0,
        is_causal=True,
        scale=1.0 / math.sqrt(D_HEAD),
        enable_gqa=n_kv_head != N_Q_HEAD,
    )  # [1, H, T, d]

    z = heads.transpose(1, 2).reshape(token_num, N_Q_HEAD * D_HEAD)
    y = F.linear(z, w_o.T, bias=None) + x
    return y, k.squeeze(0), v.squeeze(0)


def run_configuration(data_dir, run_id, n_kv_head, inputs, w_q, w_o):
    kv_dim = n_kv_head * D_HEAD
    w_k = load_tensor(data_dir / f"weights/w_k_kv{n_kv_head}.f32", D_MODEL, kv_dim)
    w_v = load_tensor(data_dir / f"weights/w_v_kv{n_kv_head}.f32", D_MODEL, kv_dim)
    out_dir = data_dir / f"reference_outputs/kv{n_kv_head}"
    out_dir.mkdir(parents=True, exist_ok=True)

    for i, phase in enumerate(PHASES):
        x = torch.cat(inputs[: i + 1])  # all original embeddings up to this phase
        y, k, v = attention_reference(x, w_q, w_k, w_v, w_o, n_kv_head)
        y = y[-inputs[i].shape[0]:]  # rows of the tokens introduced in this phase

        save_tensor(out_dir / f"{phase}_y.f32", y)
        save_tensor(out_dir / f"{phase}_k.f32", k)
        save_tensor(out_dir / f"{phase}_v.f32", v)
        meta = {
            "run_id": run_id,
            "phase": phase,
            "n_kv_head": n_kv_head,
            "cache_len": k.shape[1],
            "y_shape": ",".join(map(str, y.shape)),
            "kv_shape": ",".join(map(str, k.shape)),
        }
        text = "".join(f"{key} {value}\n" for key, value in meta.items())
        (out_dir / f"{phase}_meta.txt").write_text(text)
        print(f"n_kv_head={n_kv_head:<2} {phase:<8} y={list(y.shape)} valid_kv_len={k.shape[1]}")


@torch.no_grad()
def main():
    parser = argparse.ArgumentParser(description="PyTorch attention reference")
    parser.add_argument("data_dir", type=Path)
    parser.add_argument("n_kv_head", type=int, nargs="?", choices=KV_HEAD_SWEEP,
                        help="run one configuration (default: full sweep)")
    args = parser.parse_args()

    config = read_key_values(args.data_dir / "config.txt")
    check_data_config(config)

    inputs = [
        load_tensor(args.data_dir / f"inputs/x_{phase}.f32",
                    INITIAL_TOKEN_NUM if phase == "prefill" else 1, D_MODEL)
        for phase in PHASES
    ]
    w_q = load_tensor(args.data_dir / "weights/w_q.f32", D_MODEL, N_Q_HEAD * D_HEAD)
    w_o = load_tensor(args.data_dir / "weights/w_o.f32", N_Q_HEAD * D_HEAD, D_MODEL)

    for n_kv_head in [args.n_kv_head] if args.n_kv_head else KV_HEAD_SWEEP:
        run_configuration(args.data_dir, config["run_id"], n_kv_head, inputs, w_q, w_o)


if __name__ == "__main__":
    main()
