import json
import sys
import tempfile
import unittest
from pathlib import Path

TOOLS_DIR = Path(__file__).resolve().parent.parent
if str(TOOLS_DIR) not in sys.path:
    sys.path.insert(0, str(TOOLS_DIR))

import PerfReportAggregator as agg  # noqa: E402


def _make_perf_compare(config: str = "Development", git_sha: str = "abc123", scale: float = 1.0, loop: int = 50000, vm_ms: float = 3.5) -> dict:
    return {
        "metadata": {
            "configuration": config,
            "gitSha": git_sha,
            "scale": scale,
            "warmup": 1,
            "cpu": "TestCPU",
            "timestampUtc": "2026-12-09T00:00:00Z",
            "configPath": "PerfSuiteConfig.json",
        },
        "backends": [
            {"backendId": "angelscript-mir", "displayName": "MIR", "startupCompileMs": 300.0, "compiledFunctions": 1, "totalFunctions": 1},
            {"backendId": "angelscript-llvm", "displayName": "LLVM", "startupCompileMs": 700.0, "compiledFunctions": 1, "totalFunctions": 1},
        ],
        "benchmarks": [
            {
                "name": "ScalarLoop",
                "category": "CoreCompute",
                "loop": loop,
                "repeats": 5,
                "cppMs": 0.02,
                "vmMs": vm_ms,
                "vmParityMatched": True,
                "backends": [
                    {"backendId": "angelscript-mir", "backendMs": 0.25, "speedupVsVM": vm_ms / 0.25, "ratioVsCpp": 12.5, "dispatchedViaJIT": True, "parityMatched": True},
                    {"backendId": "angelscript-llvm", "backendMs": 0.022, "speedupVsVM": vm_ms / 0.022, "ratioVsCpp": 1.1, "dispatchedViaJIT": True, "parityMatched": True},
                ],
            }
        ],
    }


def _make_jit_perf(config: str = "Development", git_sha: str = "abc123", scale: float = 1.0, input_n: int = 50000, vm_ms: float = 3.6) -> dict:
    return {
        "metadata": {
            "configuration": config,
            "gitSha": git_sha,
            "scale": scale,
            "warmup": 1,
            "cpu": "TestCPU",
            "timestampUtc": "2026-12-09T00:01:00Z",
            "configPath": "PerfSuiteConfig.json",
        },
        "benchmarkCount": 1,
        "benchmarks": [
            {
                "name": "ScalarLoop",
                "inputN": input_n,
                "vmMedianMs": vm_ms,
                "bytecodeDispatched": True,
                "bytecodeJitMedianMs": 0.028,
                "bytecodeSpeedupVsVM": vm_ms / 0.028,
                "typedAstDispatched": True,
                "typedAstJitMedianMs": 0.021,
                "typedAstSpeedupVsVM": vm_ms / 0.021,
            }
        ],
    }


def _make_compile_perf(config: str = "Development", git_sha: str = "abc123") -> dict:
    return {
        "metadata": {
            "configuration": config,
            "gitSha": git_sha,
            "scale": 1.0,
            "warmup": 0,
            "cpu": "TestCPU",
            "timestampUtc": "2026-12-09T00:02:00Z",
            "configPath": "",
        },
        "metrics": [
            {
                "name": "ColdCompile_NoCache",
                "scenario": "ColdCompile",
                "moduleCount": 64,
                "functionCount": 1088,
                "elapsedMs": 420.5,
                "checksum": 123,
                "detail": "bEnableModuleCache=false",
            }
        ],
    }


class TestPerfReportAggregator(unittest.TestCase):
    def test_valid_aggregation_produces_all_three_tables(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "PerfCompareReport.json").write_text(json.dumps(_make_perf_compare()), encoding="utf-8")
            (root / "JITPerfReport.json").write_text(json.dumps(_make_jit_perf()), encoding="utf-8")
            (root / "CompilePerfReport.json").write_text(json.dumps(_make_compile_perf()), encoding="utf-8")

            rc = agg.main(["--report-dir", str(root)])
            self.assertEqual(rc, 0)
            unified = json.loads((root / "UnifiedPerfReport.json").read_text(encoding="utf-8"))
            md = (root / "UnifiedPerfReport.md").read_text(encoding="utf-8")

            self.assertEqual(unified["benchmarkCount"], 1)
            self.assertEqual(len(unified["warnings"]), 0)
            self.assertIn("Table 1: All-Backend Benchmark Timings", md)
            self.assertIn("Table 2: Speedup vs VM", md)
            self.assertIn("Table 3: Compile & ModuleCache Hot-Reload Throughput", md)
            self.assertIn("ScalarLoop", md)
            self.assertIn("ColdCompile_NoCache", md)

    def test_fail_closed_on_configuration_mismatch(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "PerfCompareReport.json").write_text(json.dumps(_make_perf_compare(config="Development")), encoding="utf-8")
            (root / "JITPerfReport.json").write_text(json.dumps(_make_jit_perf(config="Shipping")), encoding="utf-8")

            rc = agg.main(["--report-dir", str(root)])
            self.assertNotEqual(rc, 0)
            self.assertFalse((root / "UnifiedPerfReport.json").exists())

    def test_fail_closed_on_input_n_mismatch(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "PerfCompareReport.json").write_text(json.dumps(_make_perf_compare(loop=50000)), encoding="utf-8")
            (root / "JITPerfReport.json").write_text(json.dumps(_make_jit_perf(input_n=20000)), encoding="utf-8")

            rc = agg.main(["--report-dir", str(root)])
            self.assertNotEqual(rc, 0)

    def test_vm_anchor_drift_emits_warning(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "PerfCompareReport.json").write_text(json.dumps(_make_perf_compare(vm_ms=3.5)), encoding="utf-8")
            (root / "JITPerfReport.json").write_text(json.dumps(_make_jit_perf(vm_ms=5.0)), encoding="utf-8")

            unified, md = agg.aggregate_reports(root / "PerfCompareReport.json", root / "JITPerfReport.json")
            self.assertEqual(len(unified["warnings"]), 1)
            self.assertIn("VM anchor drift", md)


if __name__ == "__main__":
    unittest.main()
