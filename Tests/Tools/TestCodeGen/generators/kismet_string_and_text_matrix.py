"""Offline generator for KismetStringAndTextMatrix (G9, GeneratedUE).

Covers stateless pure string and culture-invariant text FunctionLibraries:
- UKismetStringLibrary (`Concat_StrStr`, `Len`, `IsEmpty`, `GetSubstring`, `FindSubstring`,
  `Contains`, `ParseIntoArray`, `JoinStringArray`, `ToUpper`, `ToLower`, `StartsWith`,
  `EndsWith`, `MatchesWildcard`, `Trim`, `TrimTrailing`, `IsNumeric`, `Conv_IntToString`,
  `Conv_StringToInt`, `Conv_DoubleToString`, `Conv_VectorToString`).
- UKismetTextLibrary culture-invariant subset (`Conv_StringToText`, `Conv_TextToString`,
  `Conv_NameToText`, `MakeInvariantText`, `GetEmptyText`, `TextIsEmpty`,
  `TextIsCultureInvariant`, `TextToLower`, `TextToUpper`, `TextTrimPrecedingAndTrailing`,
  `EqualEqual_TextText`, `EqualEqual_IgnoreCase_TextText`, `Conv_IntToText`, `Conv_BoolToText`).
"""

from __future__ import annotations

from .common import PositiveCase, PositiveGroup, ThemeOutput


def _build_kismet_string_group() -> PositiveGroup:
    cases = (
        PositiveCase(
            "KismetStringConcatSliceAndSearch",
            """\
int KismetStringConcatSliceAndSearch()
{
\tFString Joined = UKismetStringLibrary::Concat_StrStr("Angel", "Script");
\tif (Joined != "AngelScript") return 1;
\tif (UKismetStringLibrary::Len(Joined) != 11) return 2;
\tif (UKismetStringLibrary::IsEmpty(Joined)) return 3;
\tif (!UKismetStringLibrary::IsEmpty("")) return 4;

\tFString Sub = UKismetStringLibrary::GetSubstring(Joined, 5, 6);
\tif (Sub != "Script") return 5;
\tif (UKismetStringLibrary::FindSubstring(Joined, "Script", true, false, 0) != 5) return 6;
\tif (!UKismetStringLibrary::Contains(Joined, "gelScr", true, false)) return 7;
\treturn 0;
}""",
            "0",
        ),
        PositiveCase(
            "KismetStringSplitJoinCaseAndMatch",
            """\
int KismetStringSplitJoinCaseAndMatch()
{
\tTArray<FString> Parts = UKismetStringLibrary::ParseIntoArray("alpha,beta,gamma", ",", true);
\tif (Parts.Num() != 3 || Parts[0] != "alpha" || Parts[2] != "gamma") return 1;

\tFString Rejoined = UKismetStringLibrary::JoinStringArray(Parts, "|");
\tif (Rejoined != "alpha|beta|gamma") return 2;

\tif (UKismetStringLibrary::ToUpper("abcXYZ") != "ABCXYZ") return 3;
\tif (UKismetStringLibrary::ToLower("AbC123") != "abc123") return 4;
\tif (!UKismetStringLibrary::StartsWith("UnrealEngine", "Unreal", ESearchCase::CaseSensitive)) return 5;
\tif (!UKismetStringLibrary::EndsWith("UnrealEngine", "Engine", ESearchCase::CaseSensitive)) return 6;
\tif (!UKismetStringLibrary::MatchesWildcard("Actor_042_Test", "Actor_*_Test", ESearchCase::CaseSensitive)) return 7;
\treturn 0;
}""",
            "0",
        ),
        PositiveCase(
            "KismetStringTrimNumericAndConversions",
            """\
int KismetStringTrimNumericAndConversions()
{
\tif (UKismetStringLibrary::Trim("   hello") != "hello") return 1;
\tif (UKismetStringLibrary::TrimTrailing("hello   ") != "hello") return 2;
\tif (!UKismetStringLibrary::IsNumeric("12345")) return 3;
\tif (UKismetStringLibrary::IsNumeric("12x45")) return 4;

\tFString IntStr = UKismetStringLibrary::Conv_IntToString(-42);
\tif (IntStr != "-42") return 5;
\tif (UKismetStringLibrary::Conv_StringToInt(IntStr) != -42) return 6;

\tFString DoubleStr = UKismetStringLibrary::Conv_DoubleToString(12.5);
\tif (!UKismetStringLibrary::Contains(DoubleStr, "12.5", false, false)) return 7;

\tFString VecStr = UKismetStringLibrary::Conv_VectorToString(FVector(1.0, 2.0, 3.0));
\tif (!UKismetStringLibrary::Contains(VecStr, "X=", false, false)) return 8;
\treturn 0;
}""",
            "0",
        ),
    )
    return PositiveGroup(
        version_tag="kismet-string-library-pure-ops",
        summary="UKismetStringLibrary concatenation, slicing, search, split/join, casing, wildcard, trimming, and conversions.",
        cases=cases,
        extra_topics=("KismetString", "StringOps"),
    )


def _build_kismet_text_group() -> PositiveGroup:
    cases = (
        PositiveCase(
            "KismetTextConversionsAndInvariantFlags",
            """\
int KismetTextConversionsAndInvariantFlags()
{
\tFText FromStr = UKismetTextLibrary::Conv_StringToText("HelloWorld");
\tif (UKismetTextLibrary::Conv_TextToString(FromStr) != "HelloWorld") return 1;

\tFText FromName = UKismetTextLibrary::Conv_NameToText(FName("TestIdentifier"));
\tif (UKismetTextLibrary::Conv_TextToString(FromName) != "TestIdentifier") return 2;

\tFText Invariant = UKismetTextLibrary::MakeInvariantText("Invariant42");
\tif (!UKismetTextLibrary::TextIsCultureInvariant(Invariant)) return 3;
\tif (UKismetTextLibrary::Conv_TextToString(Invariant) != "Invariant42") return 4;

\tFText EmptyText = UKismetTextLibrary::GetEmptyText();
\tif (!UKismetTextLibrary::TextIsEmpty(EmptyText)) return 5;
\tif (UKismetTextLibrary::TextIsEmpty(Invariant)) return 6;
\treturn 0;
}""",
            "0",
        ),
        PositiveCase(
            "KismetTextTransformTrimEqualityAndPrimitives",
            """\
int KismetTextTransformTrimEqualityAndPrimitives()
{
\tFText Mixed = UKismetTextLibrary::MakeInvariantText("  MiXeD CaSe  ");
\tFText Trimmed = UKismetTextLibrary::TextTrimPrecedingAndTrailing(Mixed);
\tif (UKismetTextLibrary::Conv_TextToString(Trimmed) != "MiXeD CaSe") return 1;

\tFText Lower = UKismetTextLibrary::TextToLower(Trimmed);
\tFText Upper = UKismetTextLibrary::TextToUpper(Trimmed);
\tif (UKismetTextLibrary::Conv_TextToString(Lower) != "mixed case") return 2;
\tif (UKismetTextLibrary::Conv_TextToString(Upper) != "MIXED CASE") return 3;

\tif (!UKismetTextLibrary::EqualEqual_TextText(Lower, UKismetTextLibrary::MakeInvariantText("mixed case"))) return 4;
\tif (UKismetTextLibrary::EqualEqual_TextText(Lower, Upper)) return 5;
\tif (!UKismetTextLibrary::EqualEqual_IgnoreCase_TextText(Lower, Upper)) return 6;

\tFText IntText = UKismetTextLibrary::Conv_IntToText(42, false, false, 1, 324);
\tif (UKismetTextLibrary::Conv_TextToString(IntText) != "42") return 7;

\tFText BoolText = UKismetTextLibrary::Conv_BoolToText(true);
\tif (UKismetTextLibrary::TextIsEmpty(BoolText)) return 8;
\treturn 0;
}""",
            "0",
        ),
    )
    return PositiveGroup(
        version_tag="kismet-text-library-culture-invariant",
        summary="UKismetTextLibrary culture-invariant conversions, emptiness checks, trimming, casing, equality, and primitive formatting.",
        cases=cases,
        extra_topics=("KismetText", "TextOps"),
    )


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="KismetStringAndTextMatrix",
        summary="Stateless pure UKismetStringLibrary and culture-invariant UKismetTextLibrary coverage matrix.",
        positive_groups=[
            _build_kismet_string_group(),
            _build_kismet_text_group(),
        ],
        domain_topic="GeneratedUE",
    )
