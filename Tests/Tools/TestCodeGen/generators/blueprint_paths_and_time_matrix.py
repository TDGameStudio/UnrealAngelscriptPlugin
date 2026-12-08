"""Offline generator for BlueprintPathsAndTimeMatrix (G9, GeneratedUE).

Covers stateless pure path, GUID, bitmask, array sort, and time FunctionLibraries:
- UBlueprintPathsLibrary (`Combine`, `GetPath`, `GetCleanFilename`, `GetBaseFilename`,
  `GetExtension`, `ChangeExtension`, `NormalizeFilename`, `Split`, `MakeStandardFilename`,
  `EngineDir`, `ProjectDir`).
- UKismetGuidLibrary (`NewGuid`, `IsValid_Guid`, `Invalidate_Guid`, `EqualEqual_GuidGuid`,
  `NotEqual_GuidGuid`, `Conv_GuidToString`, `Parse_StringToGuid`).
- UKismetNodeHelperLibrary (`MarkBit`, `BitIsMarked`, `ClearBit`, `ClearAllBits`,
  `HasUnmarkedBit`, `HasMarkedBit`, `GetFirstUnmarkedBit`).
- UKismetArrayLibrary non-CustomThunk sorts (`SortStringArray`, `SortNameArray`,
  `SortIntArray`, `SortInt64Array`, `SortFloatArray`).
- UTimeManagementBlueprintLibrary (`Conv_FrameRateToInterval`,
  `Conv_QualifiedFrameTimeToSeconds`, `Conv_TimecodeToString`, `IsValid_Framerate`,
  `TransformTime`, `SnapFrameTimeToRate`).
- UMusicalTimeFunctionLibrary (`IsValid`, `FractionalBeatsInBar`, `BarAndBeat`).
"""

from __future__ import annotations

from .common import PositiveCase, PositiveGroup, ThemeOutput


def _build_blueprint_paths_group() -> PositiveGroup:
    cases = (
        PositiveCase(
            "BlueprintPathsCombineSplitAndInspect",
            """\
int BlueprintPathsCombineSplitAndInspect()
{
\tTArray<FString> Segments;
\tSegments.Add("Game");
\tSegments.Add("Content");
\tSegments.Add("Hero.uasset");
\tFString Combined = UBlueprintPathsLibrary::Combine(Segments);
\tif (UBlueprintPathsLibrary::GetCleanFilename(Combined) != "Hero.uasset") return 1;
\tif (UBlueprintPathsLibrary::GetBaseFilename(Combined, true) != "Hero") return 2;
\tif (UBlueprintPathsLibrary::GetExtension(Combined, false) != "uasset") return 3;
\tif (UBlueprintPathsLibrary::GetPath(Combined) != "Game/Content") return 4;

\tFString Changed = UBlueprintPathsLibrary::ChangeExtension(Combined, "umap");
\tif (UBlueprintPathsLibrary::GetExtension(Changed, false) != "umap") return 5;

\tFString PathPart;
\tFString FilePart;
\tFString ExtPart;
\tUBlueprintPathsLibrary::Split(Combined, PathPart, FilePart, ExtPart);
\tif (PathPart != "Game/Content" || FilePart != "Hero" || ExtPart != "uasset") return 6;
\treturn 0;
}""",
            "0",
        ),
        PositiveCase(
            "BlueprintPathsNormalizeStandardAndEngineDirs",
            """\
int BlueprintPathsNormalizeStandardAndEngineDirs()
{
\tFString Normalized;
\tUBlueprintPathsLibrary::NormalizeFilename("Folder\\\\Sub\\\\File.txt", Normalized);
\tif (Normalized != "Folder/Sub/File.txt") return 1;

\tFString Standard;
\tUBlueprintPathsLibrary::MakeStandardFilename("Folder\\\\Sub\\\\..\\\\File.txt", Standard);
\tif (Standard.IsEmpty()) return 2;

\tif (UBlueprintPathsLibrary::EngineDir().IsEmpty()) return 3;
\tif (UBlueprintPathsLibrary::ProjectDir().IsEmpty()) return 4;
\treturn 0;
}""",
            "0",
        ),
    )
    return PositiveGroup(
        version_tag="blueprint-paths-library-ops",
        summary="UBlueprintPathsLibrary path combination, splitting, extension rewriting, normalization, and directory queries.",
        cases=cases,
        extra_topics=("BlueprintPaths", "PathsLibrary"),
    )


def _build_guid_node_and_array_sort_group() -> PositiveGroup:
    cases = (
        PositiveCase(
            "KismetGuidLifecycleAndParseRoundTrip",
            """\
int KismetGuidLifecycleAndParseRoundTrip()
{
\tFGuid G1 = UKismetGuidLibrary::NewGuid();
\tFGuid G2 = UKismetGuidLibrary::NewGuid();
\tif (!UKismetGuidLibrary::IsValid_Guid(G1)) return 1;
\tif (!UKismetGuidLibrary::NotEqual_GuidGuid(G1, G2)) return 2;

\tFString GuidStr = UKismetGuidLibrary::Conv_GuidToString(G1);
\tFGuid Parsed;
\tbool bParsed = false;
\tUKismetGuidLibrary::Parse_StringToGuid(GuidStr, Parsed, bParsed);
\tif (!bParsed || !UKismetGuidLibrary::EqualEqual_GuidGuid(G1, Parsed)) return 3;

\tUKismetGuidLibrary::Invalidate_Guid(G1);
\tif (UKismetGuidLibrary::IsValid_Guid(G1)) return 4;
\treturn 0;
}""",
            "0",
        ),
        PositiveCase(
            "KismetNodeHelperBitmaskOps",
            """\
int KismetNodeHelperBitmaskOps()
{
\tint32 Bits = 0;
\tif (UKismetNodeHelperLibrary::HasMarkedBit(Bits, 4)) return 1;
\tif (!UKismetNodeHelperLibrary::HasUnmarkedBit(Bits, 4)) return 2;

\tUKismetNodeHelperLibrary::MarkBit(Bits, 0);
\tUKismetNodeHelperLibrary::MarkBit(Bits, 2);
\tif (!UKismetNodeHelperLibrary::BitIsMarked(Bits, 0)) return 3;
\tif (UKismetNodeHelperLibrary::BitIsMarked(Bits, 1)) return 4;
\tif (!UKismetNodeHelperLibrary::BitIsMarked(Bits, 2)) return 5;
\tif (!UKismetNodeHelperLibrary::HasMarkedBit(Bits, 4)) return 6;
\tif (UKismetNodeHelperLibrary::GetFirstUnmarkedBit(Bits, 0, 4) != 1) return 7;

\tUKismetNodeHelperLibrary::ClearBit(Bits, 0);
\tif (UKismetNodeHelperLibrary::BitIsMarked(Bits, 0)) return 8;

\tUKismetNodeHelperLibrary::ClearAllBits(Bits);
\tif (UKismetNodeHelperLibrary::HasMarkedBit(Bits, 4)) return 9;
\treturn 0;
}""",
            "0",
        ),
        PositiveCase(
            "KismetArrayLibraryTypedSorts",
            """\
int KismetArrayLibraryTypedSorts()
{
\tTArray<FString> Strings;
\tStrings.Add("charlie");
\tStrings.Add("alpha");
\tStrings.Add("bravo");
\tUKismetArrayLibrary::SortStringArray(Strings, false, EArraySortOrder::Ascending);
\tif (Strings[0] != "alpha" || Strings[1] != "bravo" || Strings[2] != "charlie") return 1;

\tTArray<FName> Names;
\tNames.Add(FName("Zeta"));
\tNames.Add(FName("Alpha"));
\tNames.Add(FName("Mu"));
\tUKismetArrayLibrary::SortNameArray(Names, false, true, EArraySortOrder::Ascending);
\tif (Names[0] != FName("Alpha") || Names[2] != FName("Zeta")) return 2;

\tTArray<int32> Ints;
\tInts.Add(30);
\tInts.Add(10);
\tInts.Add(20);
\tUKismetArrayLibrary::SortIntArray(Ints, false, EArraySortOrder::Ascending);
\tif (Ints[0] != 10 || Ints[1] != 20 || Ints[2] != 30) return 3;

\tTArray<int64> Ints64;
\tInts64.Add(300000);
\tInts64.Add(100000);
\tInts64.Add(200000);
\tUKismetArrayLibrary::SortInt64Array(Ints64, false, EArraySortOrder::Descending);
\tif (Ints64[0] != 300000 || Ints64[2] != 100000) return 4;

\tTArray<float64> Floats;
\tFloats.Add(3.5);
\tFloats.Add(1.25);
\tFloats.Add(2.75);
\tUKismetArrayLibrary::SortFloatArray(Floats, false, EArraySortOrder::Ascending);
\tif (FMath::Abs(Floats[0] - 1.25) > 0.001 || FMath::Abs(Floats[2] - 3.5) > 0.001) return 5;
\treturn 0;
}""",
            "0",
        ),
    )
    return PositiveGroup(
        version_tag="kismet-guid-node-and-array-sort",
        summary="UKismetGuidLibrary round-trips, UKismetNodeHelperLibrary bitmasks, and UKismetArrayLibrary non-CustomThunk sorts.",
        cases=cases,
        extra_topics=("KismetGuid", "KismetArray"),
    )


def _build_time_and_musical_group() -> PositiveGroup:
    cases = (
        PositiveCase(
            "TimeManagementFrameRateAndTimecode",
            """\
int TimeManagementFrameRateAndTimecode()
{
\tFFrameRate Rate30;
\tRate30.Numerator = 30;
\tRate30.Denominator = 1;
\tif (!UTimeManagementBlueprintLibrary::IsValid_Framerate(Rate30)) return 1;

\tfloat32 Interval = UTimeManagementBlueprintLibrary::Conv_FrameRateToInterval(Rate30);
\tif (FMath::Abs(Interval - (1.0f / 30.0f)) > 0.001f) return 2;

\tFFrameTime Frame30 = UTimeManagementBlueprintLibrary::Multiply_SecondsFrameRate(1.0f, Rate30);
\tFQualifiedFrameTime Qualified;
\tQualified.Time = Frame30;
\tQualified.Rate = Rate30;
\tfloat32 Secs = UTimeManagementBlueprintLibrary::Conv_QualifiedFrameTimeToSeconds(Qualified);
\tif (FMath::Abs(Secs - 1.0f) > 0.001f) return 3;

\tFFrameRate Rate60;
\tRate60.Numerator = 60;
\tRate60.Denominator = 1;
\tFFrameTime Transformed = UTimeManagementBlueprintLibrary::TransformTime(Frame30, Rate30, Rate60);
\tif (UTimeManagementBlueprintLibrary::Conv_FrameNumberToInteger(Transformed.FrameNumber) != 60) return 4;

\tFFrameTime Snapped = UTimeManagementBlueprintLibrary::SnapFrameTimeToRate(Transformed, Rate60, Rate30);
\tif (UTimeManagementBlueprintLibrary::Conv_FrameNumberToInteger(Snapped.FrameNumber) != 60) return 5;

\tFTimecode TC;
\tTC.Hours = 1;
\tTC.Minutes = 2;
\tTC.Seconds = 3;
\tTC.Frames = 4;
\tTC.bDropFrameFormat = false;
\tFString TCStr = UTimeManagementBlueprintLibrary::Conv_TimecodeToString(TC, false);
\tif (TCStr != "01:02:03:04") return 6;
\treturn 0;
}""",
            "0",
        ),
        PositiveCase(
            "MusicalTimeValidationAndBarBeat",
            """\
int MusicalTimeValidationAndBarBeat()
{
\tFMusicalTime DefaultTime;
\tif (UMusicalTimeFunctionLibrary::IsValid(DefaultTime)) return 1;

\tfloat32 FracBeat = UMusicalTimeFunctionLibrary::FractionalBeatsInBar(DefaultTime);
\tif (FMath::Abs(FracBeat) > 0.001f) return 2;

\tfloat32 FracBars = UMusicalTimeFunctionLibrary::FractionalBars(DefaultTime);
\tif (FMath::Abs(FracBars) > 0.001f) return 3;

\tint32 OutBar = -1;
\tfloat32 OutBeat = -1.0f;
\tUMusicalTimeFunctionLibrary::BarAndBeat(DefaultTime, OutBar, OutBeat);
\tif (OutBar != 0 || FMath::Abs(OutBeat) > 0.001f) return 4;
\treturn 0;
}""",
            "0",
        ),
    )
    return PositiveGroup(
        version_tag="time-management-and-musical-time",
        summary="UTimeManagementBlueprintLibrary frame-rate/timecode conversions and UMusicalTimeFunctionLibrary bar/beat calculations.",
        cases=cases,
        extra_topics=("TimeManagement", "MusicalTime"),
    )


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="BlueprintPathsAndTimeMatrix",
        summary="Stateless pure UBlueprintPathsLibrary, UKismetGuidLibrary, UKismetNodeHelperLibrary, UKismetArrayLibrary, UTimeManagementBlueprintLibrary, and UMusicalTimeFunctionLibrary coverage matrix.",
        positive_groups=[
            _build_blueprint_paths_group(),
            _build_guid_node_and_array_sort_group(),
            _build_time_and_musical_group(),
        ],
        domain_topic="GeneratedUE",
    )
