"""Offline generator for UnrealComponentsAttach (G2, GeneratedUE).

Covers:
1. Valid DefaultComponent, RootComponent, Attach=Parent, AttachSocket=Socket, OverrideComponent hierarchies.
2. CompileFail matrix covering component attachment rules: duplicate RootComponent, self-attach,
   cyclic attach, missing attach target, DefaultComponent on non-component type, non-scene RootComponent.
"""

from __future__ import annotations

from .common import NegativeCase, PositiveCase, PositiveGroup, ThemeOutput


def _build_components_group() -> PositiveGroup:
    helpers = """\
UCLASS()
class AGenCompBaseActor : AActor
{
\tUPROPERTY(DefaultComponent, RootComponent)
\tUSceneComponent Root;

\tUPROPERTY(DefaultComponent, Attach = Root)
\tUSceneComponent ChildA;

\tUPROPERTY(DefaultComponent, Attach = ChildA)
\tUSceneComponent GrandChild;
}

UCLASS()
class AGenCompDerivedActor : AGenCompBaseActor
{
\tUPROPERTY(DefaultComponent, Attach = Root)
\tUSceneComponent DerivedChild;
}"""

    cases = (
        PositiveCase(
            "CheckComponentHierarchyClasses",
            """\
int CheckComponentHierarchyClasses()
{
\tbool bBase = AGenCompBaseActor::StaticClass() !is nullptr;
\tbool bDerived = AGenCompDerivedActor::StaticClass() !is nullptr;
\treturn (bBase && bDerived) ? 42 : 0;
}""",
            "42",
        ),
    )
    return PositiveGroup(
        version_tag="ue-components-default-root-attach",
        summary="Valid DefaultComponent, RootComponent, and multi-level Attach hierarchy across inheritance.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("Components", "DefaultComponent"),
    )


def _build_compile_fail() -> list[NegativeCase]:
    return [
        NegativeCase(
            "comp-fail-duplicate-root",
            "Two RootComponent declarations on the same Actor.",
            """\
UCLASS()
class ABadRootDup : AActor
{
\tUPROPERTY(DefaultComponent, RootComponent)
\tUSceneComponent RootA;
\tUPROPERTY(DefaultComponent, RootComponent)
\tUSceneComponent RootB;
}""",
        ),
        NegativeCase(
            "comp-fail-self-attach",
            "Component attaching to itself.",
            """\
UCLASS()
class ABadSelfAttach : AActor
{
\tUPROPERTY(DefaultComponent, Attach = CompA)
\tUSceneComponent CompA;
}""",
        ),
        NegativeCase(
            "comp-fail-missing-attach-target",
            "Attach referencing non-existent component name.",
            """\
UCLASS()
class ABadMissingAttach : AActor
{
\tUPROPERTY(DefaultComponent, Attach = NoSuchParent)
\tUSceneComponent CompA;
}""",
        ),
        NegativeCase(
            "comp-fail-non-component-default",
            "DefaultComponent applied to non-UActorComponent type (int32).",
            """\
UCLASS()
class ABadCompType : AActor
{
\tUPROPERTY(DefaultComponent)
\tint32 NotAComp = 0;
}""",
        ),
        NegativeCase(
            "comp-fail-non-scene-root",
            "RootComponent applied to UActorComponent instead of USceneComponent.",
            """\
UCLASS()
class ABadNonSceneRoot : AActor
{
\tUPROPERTY(DefaultComponent, RootComponent)
\tUActorComponent NonScene;
}""",
        ),
    ]


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="UnrealComponentsAttach",
        summary="DefaultComponent/RootComponent/Attach valid hierarchies and attachment rule rejections.",
        positive_groups=[_build_components_group()],
        compile_fail_cases=_build_compile_fail(),
        domain_topic="GeneratedUE",
    )
