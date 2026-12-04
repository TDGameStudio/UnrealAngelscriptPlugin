"""Offline generator for the OverloadResolution Core theme (G1).

Covers:
1. Overload ranking: exact match > numeric widening > narrowing > default argument > const vs non-const.
2. Class method const-qualification overload selection.
3. CompileFail cases: ambiguous numeric conversion overloads, duplicate identical signatures.
"""

from __future__ import annotations

from .common import NegativeCase, PositiveCase, PositiveGroup, ThemeOutput


def _build_overload_ranking_group() -> PositiveGroup:
    helpers = """\
int Pick(int A) { return 10; }
int Pick(float32 A) { return 20; }
int Pick(float64 A) { return 30; }
int Pick(int A, int B) { return 40 + A + B; }

int PickDefault(float32 A) { return 100 + int(A); }
int PickDefault(int A, int B = 5) { return 200 + A + B; }

class ConstOverloadHost
{
\tint Read() { return 11; }
\tint Read() const { return 22; }
}"""

    cases = (
        PositiveCase("OverloadExactInt", "int OverloadExactInt() { return Pick(1); }", "10"),
        PositiveCase("OverloadExactFloat32", "int OverloadExactFloat32() { return Pick(1.0f); }", "20"),
        PositiveCase("OverloadExactFloat64", "int OverloadExactFloat64() { return Pick(1.0); }", "30"),
        PositiveCase("OverloadTwoArgs", "int OverloadTwoArgs() { return Pick(2, 3); }", "45"),
        PositiveCase("OverloadExactFloatDefault", "int OverloadExactFloatDefault() { return PickDefault(7.0f); }", "107"),
        PositiveCase("OverloadUsesOneArgDefault", "int OverloadUsesOneArgDefault() { return PickDefault(7); }", "212"),
        PositiveCase("OverloadUsesTwoArgDefault", "int OverloadUsesTwoArgDefault() { return PickDefault(7, 8); }", "215"),
        PositiveCase(
            "OverloadNonConstMethod",
            """\
int OverloadNonConstMethod()
{
\tConstOverloadHost H;
\treturn H.Read();
}""",
            "11",
        ),
        PositiveCase(
            "OverloadConstMethod",
            """\
int OverloadConstMethod()
{
\tconst ConstOverloadHost H;
\treturn H.Read();
}""",
            "22",
        ),
    )
    return PositiveGroup(
        version_tag="overload-ranking-matrix",
        summary="Overload resolution across exact match, arity, default arguments, and const-method qualification.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("OverloadResolution",),
    )


def _build_compile_fail() -> list[NegativeCase]:
    return [
        NegativeCase(
            "ovr-fail-duplicate-sig",
            "Duplicate function signature with identical parameter types.",
            "int Dup(int A) { return A; }\nint Dup(int B) { return B + 1; }",
        ),
        NegativeCase(
            "ovr-fail-ambiguous-conversion",
            "Ambiguous overload call between float32 and float64 from int.",
            "int Amb(float32 X) { return 1; }\nint Amb(float64 X) { return 2; }\nint CallAmb() { return Amb(5); }",
        ),
        NegativeCase(
            "ovr-fail-no-match",
            "No matching overload for argument count.",
            "int OnlyTwo(int A, int B) { return A + B; }\nint BadCall() { return OnlyTwo(1); }",
        ),
    ]


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="OverloadResolution",
        summary="Function and method overload resolution ranking and ambiguity/duplicate signature rejections.",
        positive_groups=[_build_overload_ranking_group()],
        compile_fail_cases=_build_compile_fail(),
        domain_topic="GeneratedCore",
    )
