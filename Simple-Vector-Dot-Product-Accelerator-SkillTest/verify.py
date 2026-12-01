#!/usr/bin/env python3
"""Cross-check the simulator instruction log, VCD, and native power report."""

from bisect import bisect_right
from collections import defaultdict
import csv
from itertools import accumulate
from math import isclose
from pathlib import Path
import re

ARTIFACTS = Path(__file__).resolve().parent / "artifacts"
CPU_PS = 10_000
DPC_PS = 20_000
MASK32 = (1 << 32) - 1
MASK64 = (1 << 64) - 1
VECTORS = [
    (list(range(1, 17)), [1] * 16),
    ([MASK32 - i for i in range(16)], [0x80000001 + i for i in range(16)]),
    (list(range(1, 17)), [0] * 16),
]


def decode_log():
    text = re.sub(r"\x1b\[[0-9;]*m", "", (ARTIFACTS / "simulation.log").read_text())
    events = defaultdict(list)
    header = re.compile(r"^(\d+):\s+(-?\d+):\s+\[(\S+)\s*\]\s+(.*)$")
    for line in text.splitlines():
        if match := header.fullmatch(line):
            time, cycle, path, message = match.groups()
            events[path].append((int(time), int(cycle), message))
    return text, events


def decode_vcd():
    scopes, names = [], {}
    changes = defaultdict(dict)
    timestamp = 0
    for line in (ARTIFACTS / "all.vcd").read_text().splitlines():
        if line.startswith("$scope "):
            scopes.append(line.split()[2])
        elif line.startswith("$upscope"):
            scopes.pop()
        elif line.startswith("$var "):
            words = line.split()
            names[words[3]] = "/".join([*scopes, words[4]])
        elif line.startswith("#"):
            timestamp = int(line[1:])
        elif line.startswith(("b", "s", "r")):
            raw, identifier = line[1:].split()
            if line[0] == "b":
                value = None if any(bit in raw for bit in "xz") else int(raw, 2)
            else:
                value = raw if line[0] == "s" else float(raw)
            changes[names[identifier]][timestamp] = value
        elif line.startswith(("0", "1", "x", "z")):
            value = int(line[0]) if line[0] in "01" else None
            changes[names[line[1:]]][timestamp] = value
    return changes, timestamp


def sample(wave, time):
    timestamps = list(wave)
    return wave[timestamps[bisect_right(timestamps, time) - 1]]


def transitions(wave):
    previous = object()
    for time, value in wave.items():
        if value != previous:
            yield time, value
            previous = value


def matches(lines, pattern):
    regex = re.compile(pattern)
    return [(time, cycle, *match.groups()) for time, cycle, message in lines
            if (match := regex.fullmatch(message))]


def write_csv(filename, fields, rows):
    with (ARTIFACTS / filename).open("w", newline="") as stream:
        writer = csv.writer(stream)
        writer.writerow(fields)
        writer.writerows(rows)


def verify():
    console, logs = decode_log()
    wave, vcd_end = decode_vcd()
    cpu, timing, dpc = (logs[path] for path in
                        ("/cpu/insn", "/cpu/mac_timing", "/dpc/trace"))
    ((end_ps, _),) = matches(dpc, r"SIM_END")
    assert end_ps == vcd_end
    assert list(transitions(wave["cpu_clock/period"])) == [(0, CPU_PS)]
    assert list(transitions(wave["dpc_clock/period"])) == [(0, DPC_PS)]
    assert "$timescale 1ps $end" in (ARTIFACTS / "all.vcd").read_text()

    requests = matches(dpc, r"REQ (\d+) offset=([a-f0-9]+) write=([01])")
    responses = matches(dpc, r"RESP (\d+) data=(\d+)")
    assert len(requests) == len(responses) == 115
    mmio = []
    for number, (request, response) in enumerate(zip(requests, responses), 1):
        issue, _, identifier, address, write = request
        complete, _, response_id, data = response
        offset, write, data = int(address, 16), int(write), int(data)
        assert int(identifier) == int(response_id) == number
        assert complete - issue == 5 * DPC_PS
        assert wave["dpc/mmio_issue"][issue] == number
        assert wave["dpc/mmio_response"][complete] == number
        assert sample(wave["dpc/mmio_offset"], issue) == offset
        assert sample(wave["dpc/mmio_write"], issue) == write
        assert sample(wave["dpc/mmio_data"], complete) == data
        mmio.append((number, issue, complete, hex(offset), write, data))
    write_csv("mmio.csv", ("id", "issue_ps", "response_ps", "offset", "write", "data"), mmio)
    assert {row[1] % DPC_PS for row in mmio} == {0, CPU_PS}

    statuses = [(time, int(value)) for time, _, value in matches(dpc, r"STATE (\d+)")]
    assert [value for _, value in statuses] == [0, 1, 2, 0, 1, 2, 0, 1, 2, 0]
    assert list(transitions(wave["dpc/state"])) == statuses
    starts = [time for time, _ in matches(dpc, r"COMPUTE_START")]
    stops = [time for time, _ in matches(dpc, r"COMPUTE_DONE")]
    expected_windows = [(0, 0)] + [edge for start, stop in zip(starts, stops)
                                  for edge in ((start, 1), (stop, 0))]
    assert list(transitions(wave["dpc/computing"])) == expected_windows
    macs = matches(dpc, r"MAC (\d+) acc=(\d+)")
    assert len(starts) == len(stops) == 3 and len(macs) == 48

    console_results = re.findall(r"^DOT test=(\d) cpu=(\w{8}) dpc=(\w{8}) expected=(\w{8})$",
                                 console, re.MULTILINE)
    assert len(console_results) == 3
    assert "MAC probe passed" in console and "All dot-product cases passed" in console

    mac_rows = []
    for test, ((a, b), start, stop) in enumerate(zip(VECTORS, starts, stops)):
        busy, done, idle = statuses[1 + 3 * test:4 + 3 * test]
        assert 0 < start - busy[0] <= DPC_PS
        assert stop == done[0] and stop - start == 16 * DPC_PS
        assert start % DPC_PS == stop % DPC_PS == 0

        # Audit the bus transcript for the exact inputs and visible state reads.
        transactions = [(offset, write, data) for _, issue, complete, offset, write, data in mmio
                        if (statuses[3 * test][0] < issue and complete <= idle[0])]
        expected_writes = [(hex(4 * offset), 1, value)
                           for i in range(16)
                           for offset, value in ((i, a[i]), (16 + i, b[i]))]
        assert transactions[0] == ("0x84", 0, 0)
        assert transactions[1:33] == expected_writes
        assert transactions[33] == ("0x80", 1, 1)

        progression = [total & MASK32 for total in accumulate(x * y for x, y in zip(a, b))]
        assert transactions[34:-3] and all(row == ("0x84", 0, 1) for row in transactions[34:-3])
        assert transactions[-3:] == [("0x84", 0, 2), ("0x88", 0, progression[-1]), ("0x80", 1, 0)]
        case, *results = console_results[test]
        assert int(case) == test and [int(value, 16) for value in results] == [progression[-1]] * 3
        for index, (event, expected) in enumerate(zip(macs[16 * test:16 * (test + 1)], progression), 1):
            time, _, step, value = event
            assert (int(step), int(value), time) == (index, expected, start + index * DPC_PS)
            assert wave["dpc/mac_count"][time] == index
            assert sample(wave["dpc/accumulator"], time) == expected
            mac_rows.append((test, index, time, expected))
    assert console_results[0][1:] == ("00000088",) * 3
    write_csv("dpc_mac.csv", ("case", "step", "timestamp_ps", "accumulator_u32"), mac_rows)

    issues = matches(timing, r"ISSUE (\d+) pc=([a-f0-9]+)")
    writebacks = matches(timing, r"WRITEBACK (\d+) value=([a-f0-9]+)")
    instruction_macs = [(time, cycle) for time, cycle, message in cpu
                        if re.search(r"\b[0-9a-f]{16} mac\s+", message)]
    assert len(issues) == len(writebacks) == len(instruction_macs) == 51
    expected_results = [0x400000000, 0x400000009, 0xc0000001b]
    for a, b in VECTORS:
        expected_results.extend(total & MASK64 for total in accumulate(x * y for x, y in zip(a, b)))
    cpu_rows = []
    for number, (issue, writeback, insn, expected) in enumerate(
            zip(issues, writebacks, instruction_macs, expected_results), 1):
        issue_ps, issue_cycle, issue_id, pc = issue
        write_ps, write_cycle, write_id, value = writeback
        assert int(issue_id) == int(write_id) == number
        assert write_ps - issue_ps == 2 * CPU_PS and write_cycle - issue_cycle == 2
        assert (issue_ps, issue_cycle) == insn
        assert int(value, 16) == expected
        assert wave["cpu/mac_issue"][issue_ps] == wave["cpu/mac_writeback"][write_ps] == number
        assert sample(wave["cpu/mac_value"], write_ps) == expected
        assert wave["cpu/pc"][issue_ps] == int(pc, 16)
        assert wave["cpu/label"][issue_ps] == "mac" and "_mac_" in wave["cpu/asm"][issue_ps]
        cpu_rows.append((number, issue_ps, write_ps, pc, value))
    ((consumer, _, consumer_pc, result),) = matches(
        cpu, r"probe_consumer:.*\b([0-9a-f]{16}) addi\s+.*a0=([0-9a-f]{16}).*")
    assert issues[1][0] == writebacks[0][0] and consumer == writebacks[1][0]
    assert wave["cpu/pc"][consumer] == int(consumer_pc, 16)
    assert int(result, 16) == 0x40000000a
    x5 = wave["cpu/regfile/x5"]
    assert sample(x5, writebacks[0][0] - CPU_PS) == 0x100000000
    assert x5[writebacks[0][0]] == 0x400000000
    assert x5[writebacks[1][0]] == 0x400000009
    write_csv("cpu_mac.csv", ("id", "issue_ps", "writeback_ps", "pc_hex", "value_hex"), cpu_rows)

    power_rows = {}
    for line in (ARTIFACTS / "power_report.csv").read_text().splitlines():
        if line.startswith(("/cpu/power_trace;", "/dpc/power_trace;")):
            name, dynamic, leakage, total, _ = line.split(";")
            triple = tuple(float(value) for value in (leakage, dynamic, total))
            if name in power_rows:
                assert power_rows[name] == triple
            power_rows[name] = triple

    def close(observed, expected):
        assert isclose(observed, expected, rel_tol=0, abs_tol=5.1e-13), (observed, expected)

    cpu_power = power_rows["/cpu/power_trace"]
    dpc_power = power_rows["/dpc/power_trace"]
    compute_energy_pj = 0.001 * sum(stop - start for start, stop in zip(starts, stops))
    mmio_energy_pj = 4 * len(mmio)
    close(cpu_power[0], 0.0002)
    close(cpu_power[1], len(cpu) * 10 / end_ps)
    close(dpc_power[0], 0.00005)
    close(dpc_power[1], (compute_energy_pj + mmio_energy_pj) / end_ps)
    for static, dynamic, total in (cpu_power, dpc_power):
        close(total, static + dynamic)
    for component, power in (("cpu", cpu_power), ("dpc", dpc_power)):
        assert sample(wave[f"{component}/static_power_trace"], 0) == power[0]
    dpc_dynamic = wave["dpc/dyn_power_trace"]
    for time in sorted(set(dpc_dynamic) | set(wave["dpc/computing"])):
        computing = sample(wave["dpc/computing"], time)
        watts = sample(dpc_dynamic, time)
        assert (0.001 if computing else 0) <= watts <= (0.0012 if computing else 0.0002)
    assert {0, 0.0002, 0.001, 0.0012} <= set(dpc_dynamic.values())

    print(f"PASS functional cases: {', '.join(row[1] for row in console_results)}")
    print(f"PASS {len(mmio)} MMIO transactions at 100 ns; both CPU phases exercised")
    print("PASS 3 DPC windows of 320 ns with 16 MACs at 20 ns intervals each")
    print("PASS 51 CPU MAC writebacks at 20 ns; dependent MAC and ADDI issue on writeback")
    for test, (start, stop) in enumerate(zip(starts, stops)):
        print(f"Case {test}: compute {start / 1000:.0f}–{stop / 1000:.0f} ns")
    print(f"Power window: {end_ps / 1000:.0f} ns; CPU: {len(cpu)} instructions")
    print(f"DPC dynamic energy: {compute_energy_pj:g} pJ compute + {mmio_energy_pj:g} pJ MMIO")
    print("PASS native component power accounting and DPC power waveform")
    print("Component      Static (mW)  Dynamic (mW)  Total (mW)")
    combined = [a + b for a, b in zip(cpu_power, dpc_power)]
    for name, triple in (("CPU", cpu_power), ("DPC", dpc_power), ("CPU + DPC", combined)):
        print(f"{name:12} " + "  ".join(f"{value * 1000:12.9f}" for value in triple))


if __name__ == "__main__":
    if not __debug__:
        raise SystemExit("Run verify.py with Python assertions enabled.")
    verify()
