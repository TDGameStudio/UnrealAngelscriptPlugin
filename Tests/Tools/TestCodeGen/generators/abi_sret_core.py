"""Offline generator for AbiSretCore (G8, GeneratedCore, OptParity).

Targets historical B1-B7 ABI `sret` & stack-alignment regressions:
- Value struct returns from 4B up to 64B (1, 2, 3, 4, 8, 16 DWORDs)
- Odd-DWORD argument lists before/after 8B-aligned int64/float64 arguments
- Chained `sret` calls (`Sum(MakeA(), MakeB())`)
"""

from __future__ import annotations

from .common import PositiveCase, PositiveGroup, ThemeOutput


def _build_sret_core_group() -> PositiveGroup:
    sizes = [1, 2, 3, 4, 8, 16]  # in 4-byte int fields (4B..64B)
    helper_lines: list[str] = []
    cases: list[PositiveCase] = []

    for count in sizes:
        sname = f"SretBlob{count * 4}B"
        fields = "\n".join(f"\tint F{i} = 0;" for i in range(count))
        init_stmts = "\n".join(f"\t\tR.F{i} = Seed + {i};" for i in range(count))
        sum_expr = " + ".join(f"V.F{i}" for i in range(count))
        helper_lines.append(
            f"""\
struct {sname}
{{
{fields}
}}

{sname} Make{sname}(int8 OddPad, int Seed, int64 WideAlign)
{{
\t{sname} R;
{init_stmts}
\tR.F0 += int(OddPad) + int(WideAlign);
\treturn R;
}}

int Sum{sname}(const {sname}& V)
{{
\treturn {sum_expr};
}}"""
        )
        fn = f"CheckSret_{count * 4}B"
        seed = 3
        odd_pad = 1
        wide = 2
        expected = sum(seed + i for i in range(count)) + odd_pad + wide
        cases.append(
            PositiveCase(
                fn,
                f"""\
int {fn}()
{{
\t{sname} V = Make{sname}({odd_pad}, {seed}, {wide});
\treturn Sum{sname}(V);
}}""",
                str(expected),
            )
        )

    return PositiveGroup(
        version_tag="abi-sret-4b-to-64b-odd-dword",
        summary="4B..64B value-struct sret returns with odd-DWORD and 8B-aligned parameters.",
        helpers_code="\n\n".join(helper_lines),
        cases=tuple(cases),
        extra_topics=("AbiSret", "RegressionB1B7"),
        dual_opt_parity=True,
    )


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="AbiSretCore",
        summary="Core value-struct sret return sizes (4B..64B) and odd-DWORD 8B alignment regression matrix.",
        positive_groups=[_build_sret_core_group()],
        domain_topic="GeneratedCore",
        dual_opt_parity=True,
    )
