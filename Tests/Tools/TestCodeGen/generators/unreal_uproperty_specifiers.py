"""Offline generator for UnrealUPropertySpecifiers (G2, GeneratedUE).

Covers UPROPERTY specifier combinations (EditAnywhere, EditDefaultsOnly, EditInstanceOnly,
VisibleAnywhere, VisibleDefaultsOnly, VisibleInstanceOnly, BlueprintReadWrite, BlueprintReadOnly,
BlueprintHidden, Transient, DuplicateTransient, NonPIETransient, SaveGame, Interp, AdvancedDisplay,
NoClear, Config, GlobalConfig, Replicated, NotReplicated, Category, Meta=(ClampMin/ClampMax/EditCondition)).
Strictly excludes retired BlueprintGetter/BlueprintSetter from positive cases.
"""

from __future__ import annotations

from .common import NegativeCase, PositiveCase, PositiveGroup, ThemeOutput


def _build_uproperty_group() -> PositiveGroup:
    prop_specs = [
        ("Default", ""),
        ("EditAnywhere", "EditAnywhere"),
        ("EditDefaultsOnly", "EditDefaultsOnly"),
        ("EditInstanceOnly", "EditInstanceOnly"),
        ("VisibleAnywhere", "VisibleAnywhere"),
        ("VisibleDefaultsOnly", "VisibleDefaultsOnly"),
        ("VisibleInstanceOnly", "VisibleInstanceOnly"),
        ("BlueprintReadWrite", "BlueprintReadWrite"),
        ("BlueprintReadOnly", "BlueprintReadOnly"),
        ("BlueprintHidden", "BlueprintHidden"),
        ("Transient", "Transient"),
        ("SkipSerialization", "SkipSerialization"),
        ("SaveGame", "SaveGame"),
        ("Interp", "Interp"),
        ("AdvancedDisplay", "AdvancedDisplay"),
        ("NoClear", "NoClear"),
        ("Config", "Config"),
        ("Category", 'Category = "GenProps"'),
        ("ClampMeta", 'EditAnywhere, Meta = (ClampMin = "0", ClampMax = "100")'),
        ("UIMeta", 'EditAnywhere, Meta = (UIMin = "1", UIMax = "50", DisplayName = "GenProp")'),
    ]
    fields: list[str] = []
    cases: list[PositiveCase] = []
    for idx, (label, spec) in enumerate(prop_specs, start=1):
        fields.append(f"\tUPROPERTY({spec})\n\tint32 Prop_{label} = {idx};")
        fn = f"ReadProp_{label}"
        cases.append(
            PositiveCase(
                fn,
                f"""\
int {fn}()
{{
\tUGenUPropHost Host = Cast<UGenUPropHost>(NewObject(nullptr, UGenUPropHost::StaticClass()));
\treturn Host.Prop_{label};
}}""",
                str(idx),
            )
        )

    not_rep_idx = len(prop_specs) + 1
    cases.append(
        PositiveCase(
            "ReadProp_NotReplicated",
            f"""\
int ReadProp_NotReplicated()
{{
\tFGenUPropNotRepStruct S;
\treturn S.Prop_NotReplicated;
}}""",
            str(not_rep_idx),
        )
    )

    helpers = (
        f"USTRUCT()\nstruct FGenUPropNotRepStruct\n{{\n\tUPROPERTY(NotReplicated)\n\tint32 Prop_NotReplicated = {not_rep_idx};\n}}\n\n"
        + "UCLASS()\nclass UGenUPropHost : UObject\n{\n"
        + "\n\n".join(fields)
        + "\n}"
    )
    return PositiveGroup(
        version_tag="ue-uproperty-specifier-matrix",
        summary="21 UPROPERTY specifier and metadata combinations on UObject fields.",
        helpers_code=helpers,
        cases=tuple(cases),
        extra_topics=("UPROPERTY", "UnrealReflection"),
    )


def _build_compile_fail() -> list[NegativeCase]:
    return [
        NegativeCase(
            "uprop-fail-retired-bp-getter",
            "Retired BlueprintGetter specifier is rejected.",
            "UCLASS()\nclass UBadProp1 : UObject {\n\tUPROPERTY(BlueprintGetter = GetVal)\n\tint32 Val = 0;\n}",
        ),
        NegativeCase(
            "uprop-fail-retired-bp-setter",
            "Retired BlueprintSetter specifier is rejected.",
            "UCLASS()\nclass UBadProp2 : UObject {\n\tUPROPERTY(BlueprintSetter = SetVal)\n\tint32 Val = 0;\n}",
        ),
        NegativeCase(
            "uprop-fail-notreplicated-on-class",
            "NotReplicated specifier is only allowed on structs, not UCLASS.",
            "UCLASS()\nclass UBadProp3 : UObject {\n\tUPROPERTY(NotReplicated)\n\tint32 Val = 0;\n}",
        ),
        NegativeCase(
            "uprop-fail-on-local",
            "UPROPERTY is forbidden on local variables.",
            "void BadLocal() { UPROPERTY() int32 X = 1; }",
        ),
    ]


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="UnrealUPropertySpecifiers",
        summary="UPROPERTY specifier & metadata matrix plus retired BlueprintGetter/Setter rejections.",
        positive_groups=[_build_uproperty_group()],
        compile_fail_cases=_build_compile_fail(),
        domain_topic="GeneratedUE",
    )
