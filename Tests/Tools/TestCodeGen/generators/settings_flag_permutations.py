"""Offline generator for SettingsFlagPermutations (G6, GeneratedUE).

Covers `UCLASS(Config = Game)` / `UPROPERTY(Config)` schema declarations and constant
preprocessor conditional evaluation (`#if 1`, `#if !0`, `#if 0 ... #elif 1 ... #else`).
"""

from __future__ import annotations

from .common import PositiveCase, PositiveGroup, ThemeOutput


def _build_settings_group() -> PositiveGroup:
    helpers = """\
UCLASS(Config = Game)
class UGenSettingsProbe : UObject
{
\tUPROPERTY(Config)
\tint32 IntSetting = 20;

\tUPROPERTY(Config)
\tbool bFlagSetting = true;

\tUPROPERTY(Config)
\tfloat32 FloatSetting = 2.0f;
}"""

    cases = (
        PositiveCase(
            "SettingsConfigSchemaProbe",
            """\
int SettingsConfigSchemaProbe()
{
\tUGenSettingsProbe P = Cast<UGenSettingsProbe>(NewObject(nullptr, UGenSettingsProbe::StaticClass()));
\treturn P.IntSetting + (P.bFlagSetting ? 20 : 0) + Cast<int>(P.FloatSetting);
}""",
            "42",
        ),
        PositiveCase(
            "SettingsTargetPreprocessorTruthTable",
            """\
int SettingsTargetPreprocessorTruthTable()
{
\tint32 Bits = 0;
#if 1
\tBits += 30;
#endif
#if !0
\tBits += 2;
#endif
#if 0
\tBits += 100;
#elif 1
\tBits += 10;
#else
\tBits += 200;
#endif
\treturn Bits;
}""",
            "42",
        ),
    )
    return PositiveGroup(
        version_tag="settings-config-and-preproc-matrix",
        summary="Config UPROPERTY schema probe and preprocessor flag truth-table combinations.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("Settings", "RuntimeLifecycle"),
    )


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="SettingsFlagPermutations",
        summary="UCLASS(Config=Game) / UPROPERTY(Config) schema and constant preprocessor conditional matrix.",
        positive_groups=[_build_settings_group()],
        domain_topic="GeneratedUE",
    )
