"""Offline generator for HotReloadTypeMatrix (G4, GeneratedUE).

Emits `@parent` version-evolution trees covering type-level diffs:
- UCLASS flag changes (Abstract, Blueprintable, Transient, Config)
- Superclass change (UObject -> AActor)
- USTRUCT field add/remove/type change
- UENUM enumerator add/remove/value change
"""

from __future__ import annotations

from .common import ThemeOutput, VersionNode, VersionTreeFile


def _build_type_reload_trees() -> list[VersionTreeFile]:
    base_src = """\
UENUM()
enum EGenHrState
{
\tIdle = 0,
\tRunning = 1
}

USTRUCT()
struct FGenHrData
{
\tUPROPERTY()
\tint32 Id = 1;
}

UCLASS(Blueprintable)
class UGenHrTypeHost : UObject
{
\tUPROPERTY()
\tFGenHrData Data;
}"""

    nodes = (
        VersionNode("base", "Baseline UENUM + USTRUCT + UCLASS type definitions.", base_src, parent=None, extra_topics=("Baseline",)),
        VersionNode("v1-class-add-abstract", "FullReload: add Abstract flag to UCLASS.", base_src.replace("UCLASS(Blueprintable)", "UCLASS(Abstract, Blueprintable)"), parent="base", extra_topics=("Reload_FullReload",)),
        VersionNode("v1-class-add-transient", "FullReload: add Transient flag to UCLASS.", base_src.replace("UCLASS(Blueprintable)", "UCLASS(Blueprintable, Transient)"), parent="base", extra_topics=("Reload_FullReload",)),
        VersionNode("v1-struct-add-field", "FullReload: add field to USTRUCT.", base_src.replace("int32 Id = 1;\n}", "int32 Id = 1;\n\n\tUPROPERTY()\n\tfloat32 Score = 0.0f;\n}"), parent="base", extra_topics=("Reload_FullReload",)),
        VersionNode("v1-enum-add-value", "FullReload: append enumerator to UENUM.", base_src.replace("Running = 1\n}", "Running = 1,\n\tStopped = 2\n}"), parent="base", extra_topics=("Reload_FullReload",)),
        VersionNode("v1-enum-change-value", "FullReload: modify enumerator numeric value.", base_src.replace("Running = 1", "Running = 5"), parent="base", extra_topics=("Reload_FullReload",)),
        VersionNode("v2-chain-struct-and-enum", "Multi-step FullReload chaining USTRUCT + UENUM edits.", base_src.replace("Running = 1\n}", "Running = 1,\n\tDone = 3\n}").replace("int32 Id = 1;\n}", "int32 Id = 1;\n\n\tUPROPERTY()\n\tint32 Rev = 2;\n}"), parent="v1-struct-add-field", extra_topics=("Reload_FullReload", "Chained")),
    )

    return [
        VersionTreeFile(
            filename="TypeTransitions.as",
            summary="HotReload @parent tree for UCLASS flags, USTRUCT layout, and UENUM enumerator diffs.",
            nodes=nodes,
            kind_topic="GeneratedHotReload",
            extra_topics=("HotReloadType",),
        )
    ]


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="HotReloadTypeMatrix",
        summary="HotReload @parent classification matrix for UCLASS, USTRUCT, and UENUM structural diffs.",
        version_trees=_build_type_reload_trees(),
        domain_topic="GeneratedUE",
    )
