"""Offline generator for JITO2Stress (G7, GeneratedCore, OptParity).

Targets optimizer/LLVM-O2/MIR miscompilation hazards:
- Deep arithmetic/bitwise DAGs with shared subexpressions
- Aliased inout reference parameters (`AliasedMutate(X, X)`)
- Loop-carried dependencies with boundary constants and bitmasks
"""

from __future__ import annotations

from .common import PositiveCase, PositiveGroup, ThemeOutput


def _build_o2_stress_group() -> PositiveGroup:
    helpers = """\
void AliasMutate(int& inout A, int& inout B)
{
\tA += 5;
\tB *= 2;
\tA -= 3;
}"""

    cases = (
        PositiveCase(
            "O2DeepBitwiseArithDAG",
            """\
int O2DeepBitwiseArithDAG()
{
\tint X = 17;
\tint Y = 29;
\tint A = (X ^ Y) + (X & Y) * 2;
\tint B = ((A << 2) ^ (A >> 1)) & 0xFF;
\tint C = (B * 3 + X) ^ (Y * 5 - A);
\treturn (C & 0x7FFF);
}""",
            str((((((17 ^ 29) + (17 & 29) * 2) << 2) ^ (((17 ^ 29) + (17 & 29) * 2) >> 1)) & 0xFF) * 3 + 17 ^ (29 * 5 - ((17 ^ 29) + (17 & 29) * 2)) & 0x7FFF),
        ),
        PositiveCase(
            "O2AliasedInOutParams",
            """\
int O2AliasedInOutParams()
{
\tint X = 10;
\tAliasMutate(X, X);
\treturn X;
}""",
            "27",
        ),
        PositiveCase(
            "O2LoopCarriedXorChecksum",
            """\
int O2LoopCarriedXorChecksum()
{
\tuint State = 0x1234;
\tfor (int I = 1; I <= 16; ++I)
\t{
\t\tState = ((State << 3) ^ (State >>> 2) ^ uint(I * 31)) & 0xFFFF;
\t}
\treturn int(State);
}""",
            str(
                (lambda: (
                    lambda st: [st := ((st << 3) ^ (st >> 2) ^ (i * 31)) & 0xFFFF for i in range(1, 17)][-1]
                )(0x1234))()
            ),
        ),
    )
    # Fix exact Python precedence for O2DeepBitwiseArithDAG
    a = (17 ^ 29) + (17 & 29) * 2
    b = ((a << 2) ^ (a >> 1)) & 0xFF
    c = (b * 3 + 17) ^ (29 * 5 - a)
    exp_dag = c & 0x7FFF
    fixed_cases = (
        PositiveCase(cases[0].name, cases[0].body_code, str(exp_dag)),
        cases[1],
        cases[2],
    )
    return PositiveGroup(
        version_tag="jit-o2-dag-alias-loop-stress",
        summary="Deep bitwise/arithmetic DAG, aliased inout params, and loop-carried checksum for O2 parity.",
        helpers_code=helpers,
        cases=fixed_cases,
        extra_topics=("JIT", "O2Stress"),
        dual_opt_parity=True,
    )


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="JITO2Stress",
        summary="LLVM O2 / MIR optimizer stress matrix with deep DAGs, aliased refs, and loop checksums.",
        positive_groups=[_build_o2_stress_group()],
        domain_topic="GeneratedCore",
        dual_opt_parity=True,
    )
