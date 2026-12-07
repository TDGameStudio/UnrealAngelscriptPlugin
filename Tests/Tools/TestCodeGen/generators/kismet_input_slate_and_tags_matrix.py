"""Offline generator for KismetInputSlateAndTagsMatrix (G9, GeneratedUE).

Covers stateless pure Input, Slate, WidgetBlueprint, and GameplayTag FunctionLibraries:
- UKismetInputLibrary (`EqualEqual_KeyKey`, `EqualEqual_InputChordInputChord`,
  `Key_IsModifierKey`, `Key_IsGamepadKey`, `Key_IsMouseButton`, `Key_IsKeyboardKey`,
  `Key_IsAnalog`, `Key_IsValid`).
- USlateBlueprintLibrary (`EqualEqual_SlateBrush`, `GetLocalTopLeft`, `GetLocalSize`,
  `GetAbsoluteSize`, `AbsoluteToLocal`, `LocalToAbsolute`, `IsUnderLocation`).
- UWidgetBlueprintLibrary pure helpers (`Handled`, `Unhandled`, `NoResourceBrush`).
- UBlueprintGameplayTagLibrary (`IsGameplayTagValid`, `GetTagName`,
  `EqualEqual_GameplayTag`, `GetNumGameplayTagsInContainer`).
"""

from __future__ import annotations

from .common import PositiveCase, PositiveGroup, ThemeOutput


def _build_kismet_input_group() -> PositiveGroup:
    cases = (
        PositiveCase(
            "KismetInputKeyClassificationAndEquality",
            """\
int KismetInputKeyClassificationAndEquality()
{
\tif (!UKismetInputLibrary::EqualEqual_KeyKey(EKeys::SpaceBar, EKeys::SpaceBar)) return 1;
\tif (UKismetInputLibrary::EqualEqual_KeyKey(EKeys::SpaceBar, EKeys::Enter)) return 2;

\tif (UKismetInputLibrary::Key_IsValid(EKeys::Invalid)) return 3;
\tif (UKismetInputLibrary::Key_GetDisplayName(EKeys::SpaceBar, true).IsEmpty()) return 4;

\t// EKeys::Initialize() is only invoked by Slate/EngineLoop; assert detail predicates when initialized,
\t// and still exercise every binding in headless runners where KeyDetails are unregistered.
\tbool bHasKeyDetails = UKismetInputLibrary::Key_IsValid(EKeys::SpaceBar);
\tbool bShiftMod = UKismetInputLibrary::Key_IsModifierKey(EKeys::LeftShift);
\tbool bSpaceMod = UKismetInputLibrary::Key_IsModifierKey(EKeys::SpaceBar);
\tbool bMouse = UKismetInputLibrary::Key_IsMouseButton(EKeys::LeftMouseButton);
\tbool bKeyboard = UKismetInputLibrary::Key_IsKeyboardKey(EKeys::SpaceBar);
\tbool bGamepad = UKismetInputLibrary::Key_IsGamepadKey(EKeys::Gamepad_LeftX);
\tbool bAnalog = UKismetInputLibrary::Key_IsAnalog(EKeys::Gamepad_LeftX);
\tif (bHasKeyDetails)
\t{
\t\tif (!bShiftMod) return 5;
\t\tif (bSpaceMod) return 6;
\t\tif (!bMouse) return 7;
\t\tif (!bKeyboard) return 8;
\t\tif (!bGamepad) return 9;
\t\tif (!bAnalog) return 10;
\t}
\telse
\t{
\t\tif (bShiftMod || bSpaceMod || bMouse || bKeyboard || bGamepad || bAnalog) return 11;
\t}
\treturn 0;
}""",
            "0",
        ),
        PositiveCase(
            "KismetInputChordEquality",
            """\
int KismetInputChordEquality()
{
\tFInputChord ChordA(EKeys::SpaceBar, true, false, false, false);
\tFInputChord ChordB(EKeys::SpaceBar, true, false, false, false);
\tFInputChord ChordC(EKeys::SpaceBar, false, true, false, false);
\tif (!UKismetInputLibrary::EqualEqual_InputChordInputChord(ChordA, ChordB)) return 1;
\tif (UKismetInputLibrary::EqualEqual_InputChordInputChord(ChordA, ChordC)) return 2;
\treturn 0;
}""",
            "0",
        ),
    )
    return PositiveGroup(
        version_tag="kismet-input-library-keys-and-chords",
        summary="UKismetInputLibrary key classification predicates, key equality, and input chord equality.",
        cases=cases,
        extra_topics=("KismetInput", "InputLibrary"),
    )


def _build_slate_and_widget_pure_group() -> PositiveGroup:
    cases = (
        PositiveCase(
            "SlateGeometryAndBrushHelpers",
            """\
int SlateGeometryAndBrushHelpers()
{
\tFSlateBrush BrushA = UWidgetBlueprintLibrary::NoResourceBrush();
\tFSlateBrush BrushB = UWidgetBlueprintLibrary::NoResourceBrush();
\tif (!USlateBlueprintLibrary::EqualEqual_SlateBrush(BrushA, BrushB)) return 1;

\tFGeometry Geom;
\tFVector2D TopLeft = USlateBlueprintLibrary::GetLocalTopLeft(Geom);
\tFVector2D LocalSize = USlateBlueprintLibrary::GetLocalSize(Geom);
\tFVector2D AbsSize = USlateBlueprintLibrary::GetAbsoluteSize(Geom);
\tFVector2D LocalPt = USlateBlueprintLibrary::AbsoluteToLocal(Geom, FVector2D(0.0, 0.0));
\tFVector2D AbsPt = USlateBlueprintLibrary::LocalToAbsolute(Geom, FVector2D(0.0, 0.0));
\tbool bUnder = USlateBlueprintLibrary::IsUnderLocation(Geom, FVector2D(1000.0, 1000.0));
\tif (FMath::Abs(TopLeft.X) > 0.001 || FMath::Abs(TopLeft.Y) > 0.001) return 2;
\tif (LocalSize.X < 0.0 || LocalSize.Y < 0.0) return 3;
\tif (AbsSize.X < 0.0 || AbsSize.Y < 0.0) return 4;
\tif (FMath::Abs(LocalPt.X) > 0.001 || FMath::Abs(AbsPt.X) > 0.001) return 5;
\tif (bUnder) return 6;
\treturn 0;
}""",
            "0",
        ),
        PositiveCase(
            "WidgetBlueprintEventReplyHelpers",
            """\
int WidgetBlueprintEventReplyHelpers()
{
\tFEventReply HandledReply = UWidgetBlueprintLibrary::Handled();
\tFEventReply UnhandledReply = UWidgetBlueprintLibrary::Unhandled();
\tFSlateBrush EmptyBrush = UWidgetBlueprintLibrary::NoResourceBrush();
\tif (!USlateBlueprintLibrary::EqualEqual_SlateBrush(EmptyBrush, UWidgetBlueprintLibrary::NoResourceBrush())) return 1;
\treturn 0;
}""",
            "0",
        ),
    )
    return PositiveGroup(
        version_tag="slate-and-widget-blueprint-pure-helpers",
        summary="USlateBlueprintLibrary geometry/brush queries and UWidgetBlueprintLibrary Handled/Unhandled/NoResourceBrush pure helpers.",
        cases=cases,
        extra_topics=("SlateLibrary", "WidgetBlueprint"),
    )


def _build_gameplay_tag_pure_group() -> PositiveGroup:
    cases = (
        PositiveCase(
            "GameplayTagLibraryPureQueries",
            """\
int GameplayTagLibraryPureQueries()
{
\tFGameplayTag EmptyA;
\tFGameplayTag EmptyB;
\tif (UBlueprintGameplayTagLibrary::IsGameplayTagValid(EmptyA)) return 1;
\tif (UBlueprintGameplayTagLibrary::GetTagName(EmptyA) != NAME_None) return 2;
\tif (!UBlueprintGameplayTagLibrary::EqualEqual_GameplayTag(EmptyA, EmptyB)) return 3;

\tFGameplayTagContainer EmptyContainer;
\tif (UBlueprintGameplayTagLibrary::GetNumGameplayTagsInContainer(EmptyContainer) != 0) return 4;
\treturn 0;
}""",
            "0",
        ),
    )
    return PositiveGroup(
        version_tag="gameplay-tag-library-pure-queries",
        summary="UBlueprintGameplayTagLibrary validity, tag name, equality, and container count pure queries.",
        cases=cases,
        extra_topics=("GameplayTags", "BlueprintGameplayTag"),
    )


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="KismetInputSlateAndTagsMatrix",
        summary="Stateless pure UKismetInputLibrary, USlateBlueprintLibrary, UWidgetBlueprintLibrary, and UBlueprintGameplayTagLibrary coverage matrix.",
        positive_groups=[
            _build_kismet_input_group(),
            _build_slate_and_widget_pure_group(),
            _build_gameplay_tag_pure_group(),
        ],
        domain_topic="GeneratedUE",
    )
