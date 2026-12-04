"""Offline generator for JITOpcodePeephole (G7, GeneratedCore, OptParity).

Targets bytecode peephole / compact instruction patterns emitted when `bOptimizeByteCode=true`:
- Local variable inc/dec (`++x`, `--x`, `x += const`)
- Zero/constant comparisons (`x == 0`, `x != 0`, `x < const`, `x >= const`)
- Combined load-operate-store (`a = b + c`, `a = b + const`, `a = b * const`)
- Tagged `OptParity` to guarantee exact parity between unoptimized and peephole-optimized bytecode.
"""

from __future__ import annotations

from .common import PositiveCase, PositiveGroup, ThemeOutput


def _build_peephole_group() -> PositiveGroup:
    cases: list[PositiveCase] = []
    # Local inc/dec and constant-add/mul folding patterns
    for idx, (c1, c2) in enumerate(((1, 3), (5, 7), (10, 2), (16, 4)), start=1):
        fn = f"PeepholeArith_{idx}"
        a = c1 + 1
        b = a + c2
        c = b * 2
        d = c - c1
        cases.append(
            PositiveCase(
                fn,
                f"""\
int {fn}()
{{
\tint A = {c1};
\t++A;
\tint B = A + {c2};
\tint C = B * 2;
\tint D = C - {c1};
\treturn D;
}}""",
                str(d),
            )
        )

    # Zero-branch and constant-compare jump peepholes
    cases.append(
        PositiveCase(
            "PeepholeZeroAndConstBranches",
            """\
int PeepholeZeroAndConstBranches()
{
\tint Acc = 0;
\tfor (int I = -2; I <= 4; ++I)
\t{
\t\tif (I == 0) Acc += 100;
\t\tif (I != 0) Acc += 1;
\t\tif (I < 2) Acc += 10;
\t\tif (I >= 2) Acc += 20;
\t}
\treturn Acc;
}""",
            str(100 + 6 * 1 + 4 * 10 + 3 * 20),
        )
    )

    return PositiveGroup(
        version_tag="jit-peephole-compact-patterns",
        summary="Peephole local inc/dec, constant arithmetic, and zero/const-compare jump patterns.",
        cases=tuple(cases),
        extra_topics=("JIT", "Peephole"),
        dual_opt_parity=True,
    )


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="JITOpcodePeephole",
        summary="Bytecode optimizer peephole and compact-instruction parity matrix.",
        positive_groups=[_build_peephole_group()],
        domain_topic="GeneratedCore",
        dual_opt_parity=True,
    )
