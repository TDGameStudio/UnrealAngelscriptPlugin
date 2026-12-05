"""Offline generator for UnrealUFunctionSpecifiers (G2, GeneratedUE).

Covers UFUNCTION specifiers (BlueprintCallable, BlueprintPure, BlueprintEvent, BlueprintOverride,
CallInEditor, Category, DisplayName, Keywords, DeprecatedFunction, Meta=(ToolTip/ShortTooltip),
NotBlueprintCallable, Exec) plus compile-fail rejections.
"""

from __future__ import annotations

from .common import NegativeCase, PositiveCase, PositiveGroup, ThemeOutput


def _build_ufunction_group() -> PositiveGroup:
    fn_specs = [
        ("Default", ""),
        ("BlueprintCallable", "BlueprintCallable"),
        ("BlueprintPure", "BlueprintPure"),
        ("BlueprintEvent", "BlueprintEvent"),
        ("CallInEditor", "CallInEditor"),
        ("NotBlueprintCallable", "NotBlueprintCallable"),
        ("Category", 'BlueprintCallable, Category = "GenFuncs"'),
        ("DisplayName", 'BlueprintCallable, DisplayName = "GenDisplay"'),
        ("Keywords", 'BlueprintCallable, Keywords = "gen test func"'),
        ("MetaTooltip", 'BlueprintCallable, Meta = (ToolTip = "Generated UFUNCTION")'),
        ("Exec", "Exec"),
    ]
    methods: list[str] = []
    cases: list[PositiveCase] = []
    for idx, (label, spec) in enumerate(fn_specs, start=1):
        methods.append(
            f"\tUFUNCTION({spec})\n\tint32 Fn_{label}(int32 InVal) const {{ return InVal + {idx}; }}"
        )
        fn = f"CallUFn_{label}"
        cases.append(
            PositiveCase(
                fn,
                f"""\
int {fn}()
{{
\tUGenUFnHost Host = Cast<UGenUFnHost>(NewObject(nullptr, UGenUFnHost::StaticClass()));
\treturn Host.Fn_{label}(10);
}}""",
                str(10 + idx),
            )
        )

    helpers = "UCLASS()\nclass UGenUFnHost : UObject\n{\n" + "\n\n".join(methods) + "\n}"
    return PositiveGroup(
        version_tag="ue-ufunction-specifier-matrix",
        summary="11 UFUNCTION specifier and metadata combinations invoked on UObject.",
        helpers_code=helpers,
        cases=tuple(cases),
        extra_topics=("UFUNCTION", "UnrealReflection"),
    )


def _build_compile_fail() -> list[NegativeCase]:
    return [
        NegativeCase(
            "ufn-fail-on-field",
            "UFUNCTION applied to a member property instead of a method.",
            "UCLASS()\nclass UBadFn1 : UObject { UFUNCTION() int32 NotAFunc = 0; }",
        ),
        NegativeCase(
            "ufn-fail-override-missing-base",
            "UFUNCTION(BlueprintOverride) with no matching base BlueprintEvent.",
            "UCLASS()\nclass UBadFn2 : UObject { UFUNCTION(BlueprintOverride) void GhostEvent() {} }",
        ),
        NegativeCase(
            "ufn-fail-unknown-spec",
            "Unknown UFUNCTION specifier rejected.",
            "UCLASS()\nclass UBadFn3 : UObject { UFUNCTION(NoSuchSpecXYZ) void Foo() {} }",
        ),
    ]


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="UnrealUFunctionSpecifiers",
        summary="UFUNCTION specifier/metadata matrix and invalid UFUNCTION target/override rejections.",
        positive_groups=[_build_ufunction_group()],
        compile_fail_cases=_build_compile_fail(),
        domain_topic="GeneratedUE",
    )
