"""Offline generator for OptimizerCFGTorture (G8, GeneratedCore, OptParity).

Targets historical bytecode optimizer CFG regressions:
- Jump-to-jump chains crossing destructor cleanup barriers
- `0x100` / low-byte zero-comparison (`JLowZ`) boundary values (256, 512, 0x10000)
- `Psh+PopPtr` jump-target boundary preservation
- Tagged `OptParity` so CoreTests verifies identical results under `bOptimizeByteCode={false,true}`.
"""

from __future__ import annotations

from .common import PositiveCase, PositiveGroup, ThemeOutput


def _build_cfg_torture_group() -> PositiveGroup:
    helpers = """\
int GCfgCleanupSum = 0;

struct CfgGuard
{
\tint Weight = 0;
\tCfgGuard(int W) { Weight = W; }
\t~CfgGuard() { GCfgCleanupSum += Weight; }
}"""

    cases = (
        PositiveCase(
            "CfgJumpChainAcrossCleanupBarrier",
            """\
int CfgJumpChainAcrossCleanupBarrier()
{
\tGCfgCleanupSum = 0;
\tint Acc = 0;
\tfor (int I = 0; I < 3; ++I)
\t{
\t\tCfgGuard G(10);
\t\tif (I == 1)
\t\t{
\t\t\tCfgGuard Inner(2);
\t\t\tAcc += 10;
\t\t\tcontinue;
\t\t}
\t\tAcc += 1;
\t}
\treturn GCfgCleanupSum + Acc;
}""",
            str(30 + 2 + 12),
        ),
        PositiveCase(
            "CfgJLowZ256Boundary",
            """\
int CfgJLowZ256Boundary()
{
\tint LowZero = 0x100;
\tint HighZero = 0x10000;
\tint Score = 0;
\tif (LowZero != 0) Score += 20;
\tif (HighZero != 0) Score += 22;
\treturn Score;
}""",
            "42",
        ),
        PositiveCase(
            "CfgNestedSwitchLoopJumpTarget",
            """\
int CfgNestedSwitchLoopJumpTarget()
{
\tint Sum = 0;
\tfor (int I = 0; I < 4; ++I)
\t{
\t\tswitch (I)
\t\t{
\t\tcase 0: Sum += 2; break;
\t\tcase 1: Sum += 10; continue;
\t\tcase 2: Sum += 10; break;
\t\tdefault: Sum += 20; break;
\t\t}
\t}
\treturn Sum;
}""",
            "42",
        ),
    )
    return PositiveGroup(
        version_tag="optimizer-cfg-jump-cleanup-jlowz",
        summary="Optimizer CFG jump chains across cleanup barriers and 0x100 JLowZ boundaries.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("OptimizerCFG", "RegressionB1B7"),
        dual_opt_parity=True,
    )


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="OptimizerCFGTorture",
        summary="Bytecode optimizer CFG torture matrix (cleanup barriers, 0x100 JLowZ, jump targets) under OptParity.",
        positive_groups=[_build_cfg_torture_group()],
        domain_topic="GeneratedCore",
        dual_opt_parity=True,
    )
