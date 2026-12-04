"""Offline generator for UnrealUClassSpecifiers (G2, GeneratedUE).

Covers 16 UCLASS specifiers & metadata combinations (Abstract, Blueprintable, NotBlueprintable,
BlueprintType, Transient, Placeable, NotPlaceable, HideDropdown, DefaultToInstanced,
CollapseCategories, DontCollapseCategories, Config=Game, DefaultConfig, Meta=(DisplayName=...))
plus compile-fail rejections for conflicting/malformed UCLASS specifiers.
"""

from __future__ import annotations

from .common import NegativeCase, PositiveCase, PositiveGroup, ThemeOutput


def _build_uclass_positive_group() -> PositiveGroup:
    spec_matrix = [
        ("Default", ""),
        ("Abstract", "Abstract"),
        ("Blueprintable", "Blueprintable"),
        ("NotBlueprintable", "NotBlueprintable"),
        ("BlueprintType", "BlueprintType"),
        ("Transient", "Transient"),
        ("Placeable", "Placeable"),
        ("NotPlaceable", "NotPlaceable"),
        ("HideDropdown", "HideDropdown"),
        ("DefaultToInstanced", "DefaultToInstanced"),
        ("CollapseCategories", "CollapseCategories"),
        ("DontCollapseCategories", "DontCollapseCategories"),
        ("ConfigGame", "Config = Game"),
        ("DefaultConfig", "Config = Game, DefaultConfig"),
        ("MetaDisplayName", 'Meta = (DisplayName = "GenClass")'),
        ("CombinedFlags", 'Blueprintable, BlueprintType, Transient, Meta = (ShortTooltip = "Gen")'),
    ]
    helpers: list[str] = []
    cases: list[PositiveCase] = []
    for idx, (label, spec) in enumerate(spec_matrix, start=1):
        cls_name = f"UGenUClass_{label}"
        helpers.append(
            f"""\
UCLASS({spec})
class {cls_name} : UObject
{{
\tUPROPERTY()
\tint32 TagId = {idx};
}}"""
        )
        fn = f"CheckUClass_{label}"
        cases.append(
            PositiveCase(
                fn,
                f"""\
int {fn}()
{{
\tUClass Cls = {cls_name}::StaticClass();
\treturn Cls !is nullptr ? {idx} : 0;
}}""",
                str(idx),
            )
        )

    return PositiveGroup(
        version_tag="ue-uclass-16-specifiers",
        summary="16 UCLASS specifier and metadata combinations validated via StaticClass().",
        helpers_code="\n\n".join(helpers),
        cases=tuple(cases),
        extra_topics=("UCLASS", "UnrealReflection"),
    )


def _build_compile_fail() -> list[NegativeCase]:
    return [
        NegativeCase(
            "uclass-fail-on-struct",
            "UCLASS applied to struct instead of class.",
            "UCLASS()\nstruct FBadStruct { int32 X; }",
        ),
        NegativeCase(
            "uclass-fail-unknown-spec",
            "Unknown UCLASS specifier rejected.",
            "UCLASS(TotallyUnknownSpecXYZ)\nclass UBadSpec : UObject {}",
        ),
        NegativeCase(
            "uclass-fail-conflict-bp",
            "Conflicting Blueprintable and NotBlueprintable specifiers.",
            "UCLASS(Blueprintable, NotBlueprintable)\nclass UConflictBp : UObject {}",
        ),
        NegativeCase(
            "uclass-fail-missing-parens",
            "UCLASS without parentheses.",
            "UCLASS\nclass UNoParens : UObject {}",
        ),
    ]


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="UnrealUClassSpecifiers",
        summary="16 UCLASS specifiers/metadata combinations and conflicting UCLASS rejections.",
        positive_groups=[_build_uclass_positive_group()],
        compile_fail_cases=_build_compile_fail(),
        domain_topic="GeneratedUE",
    )
