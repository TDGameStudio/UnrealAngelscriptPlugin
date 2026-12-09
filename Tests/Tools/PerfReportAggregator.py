#!/usr/bin/env python3
"""Aggregate AngelscriptPerfTests and StaticJITRunTests JSON reports with Fail-Closed variable control."""

from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path
from typing import Any


class AggregationError(RuntimeError):
    """Raised when Fail-Closed variable control or parity checks fail."""


def _load_json(path: Path) -> dict[str, Any]:
    with path.open("r", encoding="utf-8") as handle:
        data = json.load(handle)
    if not isinstance(data, dict):
        raise AggregationError(f"Expected JSON object in {path}")
    return data


def _require_metadata(report: dict[str, Any], label: str) -> dict[str, Any]:
    meta = report.get("metadata")
    if not isinstance(meta, dict):
        raise AggregationError(f"{label} is missing required 'metadata' object")
    for field in ("configuration", "gitSha", "scale"):
        if field not in meta:
            raise AggregationError(f"{label} metadata is missing required field '{field}'")
    return meta


def _fmt_ms(val: float | None) -> str:
    if val is None:
        return "—"
    return f"`{val:.3f}`"


def _fmt_ratio(val: float | None, bold_if_ge: float | None = None, bold_if_le: float | None = None) -> str:
    if val is None:
        return "—"
    text = f"{val:.2f}×" if val < 100.0 else f"{val:,.1f}×"
    if bold_if_ge is not None and val >= bold_if_ge:
        return f"**{text}**"
    if bold_if_le is not None and val <= bold_if_le:
        return f"**{text}**"
    return f"`{text}`"


def aggregate_reports(
    perf_compare_path: Path,
    jit_perf_path: Path | None = None,
    compile_perf_path: Path | None = None,
    max_vm_drift_pct: float = 15.0,
) -> tuple[dict[str, Any], str]:
    if not perf_compare_path.exists():
        raise AggregationError(f"Missing PerfCompareReport.json: {perf_compare_path}")

    perf_report = _load_json(perf_compare_path)
    perf_meta = _require_metadata(perf_report, "PerfCompareReport.json")

    warnings: list[str] = []

    jit_rows_by_name: dict[str, dict[str, Any]] = {}
    if jit_perf_path is not None and jit_perf_path.exists():
        jit_report = _load_json(jit_perf_path)
        jit_meta = _require_metadata(jit_report, "JITPerfReport.json")

        if jit_meta["configuration"] != perf_meta["configuration"]:
            raise AggregationError(
                f"Configuration mismatch: PerfCompare={perf_meta['configuration']} vs JITPerf={jit_meta['configuration']}"
            )
        if jit_meta["gitSha"] != perf_meta["gitSha"]:
            raise AggregationError(
                f"Git SHA mismatch: PerfCompare={perf_meta['gitSha']} vs JITPerf={jit_meta['gitSha']}"
            )
        if abs(float(jit_meta["scale"]) - float(perf_meta["scale"])) > 1e-6:
            raise AggregationError(
                f"Scale mismatch: PerfCompare={perf_meta['scale']} vs JITPerf={jit_meta['scale']}"
            )

        for item in jit_report.get("benchmarks", []):
            name = item.get("name")
            if name:
                jit_rows_by_name[name] = item

    compile_metrics: list[dict[str, Any]] = []
    if compile_perf_path is not None and compile_perf_path.exists():
        compile_report = _load_json(compile_perf_path)
        compile_meta = _require_metadata(compile_report, "CompilePerfReport.json")
        if compile_meta["configuration"] != perf_meta["configuration"]:
            raise AggregationError(
                f"Configuration mismatch: PerfCompare={perf_meta['configuration']} vs CompilePerf={compile_meta['configuration']}"
            )
        if compile_meta["gitSha"] != perf_meta["gitSha"]:
            raise AggregationError(
                f"Git SHA mismatch: PerfCompare={perf_meta['gitSha']} vs CompilePerf={compile_meta['gitSha']}"
            )
        compile_metrics = list(compile_report.get("metrics", []))

    merged_rows: list[dict[str, Any]] = []
    for row in perf_report.get("benchmarks", []):
        name = str(row["name"])
        category = str(row.get("category", ""))
        loop = int(row["loop"])
        cpp_ms = float(row["cppMs"])
        vm_ms = float(row["vmMs"])

        if not row.get("vmParityMatched", False):
            raise AggregationError(f"VM parity mismatch detected on benchmark '{name}'")

        mir_ms: float | None = None
        mir_vs_vm: float | None = None
        mir_vs_cpp: float | None = None
        llvm_ms: float | None = None
        llvm_vs_vm: float | None = None
        llvm_vs_cpp: float | None = None

        for backend in row.get("backends", []):
            if not backend.get("parityMatched", False):
                raise AggregationError(
                    f"Backend '{backend.get('backendId')}' parity mismatch on benchmark '{name}'"
                )
            bid = str(backend.get("backendId", ""))
            b_ms = float(backend["backendMs"])
            b_vs_vm = float(backend["speedupVsVM"])
            b_vs_cpp = float(backend["ratioVsCpp"])
            if bid == "angelscript-mir":
                mir_ms, mir_vs_vm, mir_vs_cpp = b_ms, b_vs_vm, b_vs_cpp
            elif bid == "angelscript-llvm":
                llvm_ms, llvm_vs_vm, llvm_vs_cpp = b_ms, b_vs_vm, b_vs_cpp

        bc_ms: float | None = None
        bc_vs_vm: float | None = None
        bc_vs_cpp: float | None = None
        ast_ms: float | None = None
        ast_vs_vm: float | None = None
        ast_vs_cpp: float | None = None
        vm_drift_pct: float | None = None

        jit_row = jit_rows_by_name.get(name)
        if jit_row is not None:
            jit_n = int(jit_row["inputN"])
            if jit_n != loop:
                raise AggregationError(
                    f"InputN mismatch on benchmark '{name}': PerfCompare={loop} vs JITPerf={jit_n}"
                )
            jit_vm_ms = float(jit_row["vmMedianMs"])
            if vm_ms > 1e-6:
                vm_drift_pct = abs(jit_vm_ms - vm_ms) / vm_ms * 100.0
                if vm_drift_pct > max_vm_drift_pct:
                    warnings.append(
                        f"VM anchor drift on '{name}': PerfCompare={vm_ms:.3f}ms vs StaticJIT={jit_vm_ms:.3f}ms ({vm_drift_pct:.1f}% > {max_vm_drift_pct:.1f}%)"
                    )

            if jit_row.get("bytecodeDispatched", True):
                bc_ms = float(jit_row["bytecodeJitMedianMs"])
                bc_vs_vm = float(jit_row["bytecodeSpeedupVsVM"])
                bc_vs_cpp = (bc_ms / cpp_ms) if cpp_ms > 1e-9 else None

            if jit_row.get("typedAstDispatched", True):
                ast_ms = float(jit_row["typedAstJitMedianMs"])
                ast_vs_vm = float(jit_row["typedAstSpeedupVsVM"])
                ast_vs_cpp = (ast_ms / cpp_ms) if cpp_ms > 1e-9 else None

        merged_rows.append(
            {
                "name": name,
                "category": category,
                "loop": loop,
                "cppMs": cpp_ms,
                "vmMs": vm_ms,
                "vmVsCpp": (vm_ms / cpp_ms) if cpp_ms > 1e-9 else None,
                "mirMs": mir_ms,
                "mirVsVm": mir_vs_vm,
                "mirVsCpp": mir_vs_cpp,
                "llvmMs": llvm_ms,
                "llvmVsVm": llvm_vs_vm,
                "llvmVsCpp": llvm_vs_cpp,
                "bytecodeJitMs": bc_ms,
                "bytecodeJitVsVm": bc_vs_vm,
                "bytecodeJitVsCpp": bc_vs_cpp,
                "typedAstJitMs": ast_ms,
                "typedAstJitVsVm": ast_vs_vm,
                "typedAstJitVsCpp": ast_vs_cpp,
                "vmAnchorDriftPct": vm_drift_pct,
            }
        )

    unified: dict[str, Any] = {
        "metadata": perf_meta,
        "warnings": warnings,
        "backends": perf_report.get("backends", []),
        "benchmarkCount": len(merged_rows),
        "benchmarks": merged_rows,
        "compileMetrics": compile_metrics,
    }

    md = render_markdown(unified)
    return unified, md


def render_markdown(unified: dict[str, Any]) -> str:
    meta = unified["metadata"]
    lines: list[str] = [
        "# Unified AngelScript Performance Report",
        "",
        f"- **Configuration**: `{meta.get('configuration', 'unknown')}`",
        f"- **Git SHA**: `{meta.get('gitSha', 'unknown')}`",
        f"- **CPU**: `{meta.get('cpu', 'unknown')}`",
        f"- **Scale / Warmup**: `scale={meta.get('scale')}`, `warmup={meta.get('warmup')}`",
        f"- **Timestamp (UTC)**: `{meta.get('timestampUtc', '')}`",
        "",
    ]

    warnings = unified.get("warnings", [])
    if warnings:
        lines.append("> [!WARNING]")
        lines.append(f"> Cross-process VM anchor drift exceeded threshold on {len(warnings)} benchmark(s):")
        for warn in warnings[:10]:
            lines.append(f"> - {warn}")
        if len(warnings) > 10:
            lines.append(f"> - ... ({len(warnings) - 10} more)")
        lines.append("")

    lines.extend(
        [
            "## Table 1: All-Backend Benchmark Timings (median ms, lower is better ↓)",
            "",
            "| Benchmark | Category | N | C++ (ms) ↓ | VM (ms) ↓ | MIR (ms) ↓ | LLVM (ms) ↓ | BytecodeJIT (ms) ↓ | TypedASTJIT (ms) ↓ |",
            "| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |",
        ]
    )
    for row in unified["benchmarks"]:
        lines.append(
            f"| `{row['name']}` | {row['category']} | {row['loop']:,} "
            f"| {_fmt_ms(row['cppMs'])} | {_fmt_ms(row['vmMs'])} "
            f"| {_fmt_ms(row['mirMs'])} | {_fmt_ms(row['llvmMs'])} "
            f"| {_fmt_ms(row['bytecodeJitMs'])} | {_fmt_ms(row['typedAstJitMs'])} |"
        )

    lines.extend(
        [
            "",
            "## Table 2: Speedup vs VM (↑) & Ratio vs Native C++ (↓)",
            "",
            "| Benchmark | MIR vs VM ↑ | LLVM vs VM ↑ | BytecodeJIT vs VM ↑ | TypedASTJIT vs VM ↑ | VM vs C++ ↓ | LLVM vs C++ ↓ | TypedASTJIT vs C++ ↓ |",
            "| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |",
        ]
    )
    for row in unified["benchmarks"]:
        lines.append(
            f"| `{row['name']}` "
            f"| {_fmt_ratio(row['mirVsVm'], bold_if_ge=10.0)} "
            f"| {_fmt_ratio(row['llvmVsVm'], bold_if_ge=50.0)} "
            f"| {_fmt_ratio(row['bytecodeJitVsVm'], bold_if_ge=10.0)} "
            f"| {_fmt_ratio(row['typedAstJitVsVm'], bold_if_ge=50.0)} "
            f"| {_fmt_ratio(row.get('vmVsCpp'))} "
            f"| {_fmt_ratio(row['llvmVsCpp'], bold_if_le=2.0)} "
            f"| {_fmt_ratio(row['typedAstJitVsCpp'], bold_if_le=2.0)} |"
        )

    compile_metrics = unified.get("compileMetrics", [])
    if compile_metrics:
        lines.extend(
            [
                "",
                "## Table 3: Compile & ModuleCache Hot-Reload Throughput",
                "",
                "| Metric | Scenario | Modules | Functions | Elapsed (ms) ↓ | Detail |",
                "| --- | --- | ---: | ---: | ---: | --- |",
            ]
        )
        for m in compile_metrics:
            lines.append(
                f"| `{m['name']}` | {m['scenario']} | {m['moduleCount']} | {m['functionCount']} "
                f"| `{float(m['elapsedMs']):.2f}` | {m.get('detail', '')} |"
            )

    lines.append("")
    return "\n".join(lines)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Aggregate AngelScript performance reports.")
    parser.add_argument("--report-dir", type=Path, required=True, help="Directory containing sub-reports.")
    parser.add_argument("--perf-compare", type=Path, default=None)
    parser.add_argument("--jit-perf", type=Path, default=None)
    parser.add_argument("--compile-perf", type=Path, default=None)
    parser.add_argument("--out-json", type=Path, default=None)
    parser.add_argument("--out-md", type=Path, default=None)
    parser.add_argument("--max-vm-drift-pct", type=float, default=15.0)
    args = parser.parse_args(argv)

    report_dir: Path = args.report_dir
    perf_path = args.perf_compare or (report_dir / "PerfCompareReport.json")
    jit_path = args.jit_perf or (report_dir / "JITPerfReport.json")
    compile_path = args.compile_perf or (report_dir / "CompilePerfReport.json")
    out_json = args.out_json or (report_dir / "UnifiedPerfReport.json")
    out_md = args.out_md or (report_dir / "UnifiedPerfReport.md")

    try:
        unified, md = aggregate_reports(
            perf_compare_path=perf_path,
            jit_perf_path=jit_path if jit_path.exists() else None,
            compile_perf_path=compile_path if compile_path.exists() else None,
            max_vm_drift_pct=args.max_vm_drift_pct,
        )
    except AggregationError as exc:
        print(f"[PerfReportAggregator] ERROR: {exc}", file=sys.stderr)
        return 1

    out_json.parent.mkdir(parents=True, exist_ok=True)
    out_json.write_text(json.dumps(unified, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    out_md.write_text(md, encoding="utf-8")
    print(
        f"[PerfReportAggregator] Wrote {out_json} and {out_md} "
        f"({unified['benchmarkCount']} benchmarks, {len(unified['warnings'])} warnings)"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
