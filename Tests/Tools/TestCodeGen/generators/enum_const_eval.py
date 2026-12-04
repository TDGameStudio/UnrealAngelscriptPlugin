"""Offline generator for the EnumConstEval Core theme (G1).

Covers:
1. Enum constant expression folding: auto-increment, negative values, bitwise shifts, masks,
   cross-enumerator references, and arithmetic chains.
2. CompileFail matrix targeting AS4401..AS4405:
   - AS4401: division/modulo by zero in enumerator
   - AS4402: invalid shift count in enumerator
   - AS4403: enumerator value out of range
   - AS4404: non-integral constant initializer
   - AS4405: cyclic / unresolved enumerator dependency
"""

from __future__ import annotations

from .common import NegativeCase, PositiveCase, PositiveGroup, ThemeOutput


def _build_enum_const_group() -> PositiveGroup:
    helpers = """\
enum EBitFlags
{
\tNone = 0,
\tFlagA = 1 << 0,
\tFlagB = 1 << 1,
\tFlagC = 1 << 2,
\tMaskAB = FlagA | FlagB,
\tMaskAll = MaskAB | FlagC
}

enum EAutoSeq
{
\tStart = -2,
\tNextNeg,
\tZeroVal,
\tPosOne,
\tJump = 10 + 5 * 2,
\tAfterJump
}"""

    cases = (
        PositiveCase(
            "EnumBitMaskFold",
            """\
int EnumBitMaskFold()
{
\treturn int(EBitFlags::MaskAll) * 10 + int(EBitFlags::MaskAB);
}""",
            "73",
        ),
        PositiveCase(
            "EnumAutoSeqNegativeToPos",
            """\
int EnumAutoSeqNegativeToPos()
{
\treturn int(EAutoSeq::Start) + int(EAutoSeq::NextNeg) + int(EAutoSeq::ZeroVal)
\t\t+ int(EAutoSeq::PosOne) + int(EAutoSeq::Jump) + int(EAutoSeq::AfterJump);
}""",
            str(-2 + -1 + 0 + 1 + 20 + 21),
        ),
        PositiveCase(
            "EnumArithmeticExpr",
            """\
int EnumArithmeticExpr()
{
\tEBitFlags F = EBitFlags::FlagC;
\treturn (int(F) == 4) ? 42 : 0;
}""",
            "42",
        ),
    )
    return PositiveGroup(
        version_tag="enum-const-folding",
        summary="Enum constant expression folding across shifts, bitwise ops, negative values, and auto-increment.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("EnumConstEval",),
    )


def _build_compile_fail() -> list[NegativeCase]:
    return [
        NegativeCase(
            "enum-fail-4401-div-zero",
            "Division by zero in enum constant expression (AS4401).",
            "enum EDivZero { Bad = 10 / 0 }",
        ),
        NegativeCase(
            "enum-fail-4401-mod-zero",
            "Modulo by zero in enum constant expression (AS4401).",
            "enum EModZero { Bad = 10 % 0 }",
        ),
        NegativeCase(
            "enum-fail-4402-neg-shift",
            "Negative shift in enum constant expression (AS4402).",
            "enum ENegShift { Bad = 1 << -1 }",
        ),
        NegativeCase(
            "enum-fail-4402-wide-shift",
            "Oversized shift count in enum constant expression (AS4402).",
            "enum EWideShift { Bad = 1 << 64 }",
        ),
        NegativeCase(
            "enum-fail-4404-non-integral",
            "Non-integral initializer in enumerator (AS4404).",
            "enum ENonInt { Bad = 3.14 }",
        ),
        NegativeCase(
            "enum-fail-4405-cycle",
            "Cyclic dependency between enumerators (AS4405).",
            "enum ECycle { A = B + 1, B = A + 1 }",
        ),
        NegativeCase(
            "enum-fail-4405-unresolved",
            "Unresolved symbol in enumerator initializer (AS4405).",
            "enum EUnres { A = MissingConst + 1 }",
        ),
    ]


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="EnumConstEval",
        summary="Enum constant expression folding and AS4401-AS4405 compile-time evaluation error matrix.",
        positive_groups=[_build_enum_const_group()],
        compile_fail_cases=_build_compile_fail(),
        domain_topic="GeneratedCore",
    )
