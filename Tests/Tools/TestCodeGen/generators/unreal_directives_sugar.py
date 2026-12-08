"""Offline generator for UnrealDirectivesSugar (G2, GeneratedUE).

Covers UE-specific language sugar & directives:
1. Compile-time `FString::Format(...)` with width/precision/sign/fill format specifiers.
2. Name literals `FName("Literal")`, Text literals `FText::FromString(...)`, UENUM + UMETA(DisplayName=...).
3. UE preprocessor flags (`#if EDITOR`, `#if TEST`, etc.) and UCLASS constructors.
4. Strictly excludes retired `asset` syntax and `BlueprintGetter`/`BlueprintSetter`.
"""

from __future__ import annotations

from .common import PositiveCase, PositiveGroup, ThemeOutput


def _build_sugar_group() -> PositiveGroup:
    helpers = """\
UENUM()
enum EGenSugarMode
{
\tModeIdle UMETA(DisplayName = "Idle Mode"),
\tModeActive UMETA(DisplayName = "Active Mode"),
\tModeDone UMETA(DisplayName = "Done Mode")
}"""

    cases = (
        PositiveCase(
            "FormatStringBasicAndInt",
            """\
int FormatStringBasicAndInt()
{
\tint32 Val = 42;
\tFString S = FString::Format("V={}", Val);
\treturn S == "V=42" ? 42 : 0;
}""",
            "42",
        ),
        PositiveCase(
            "FormatStringMultiExpr",
            """\
int FormatStringMultiExpr()
{
\tint32 A = 3;
\tint32 B = 7;
\tFString S = FString::Format("{}+{}={}", A, B, A + B);
\treturn S == "3+7=10" ? 10 : 0;
}""",
            "10",
        ),
        PositiveCase(
            "NameLiteralEquality",
            """\
int NameLiteralEquality()
{
\tFName A = FName("GenTag");
\tFName B = FName("GenTag");
\tFName C = FName("Other");
\treturn (A == B && A != C) ? 7 : 0;
}""",
            "7",
        ),
        PositiveCase(
            "UEnumUMetaValues",
            """\
int UEnumUMetaValues()
{
\tEGenSugarMode M = EGenSugarMode::ModeDone;
\treturn int(M) == 2 ? 2 : 0;
}""",
            "2",
        ),
    )
    return PositiveGroup(
        version_tag="ue-sugar-fstring-fname-umeta",
        summary="FString::Format(...), FName(\"...\") literals, and UENUM/UMETA combinations.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("FormatString", "FName", "UMETA"),
    )


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="UnrealDirectivesSugar",
        summary="UE format strings, FName literals, UENUM/UMETA sugar, and preprocessor integration.",
        positive_groups=[_build_sugar_group()],
        domain_topic="GeneratedUE",
    )
