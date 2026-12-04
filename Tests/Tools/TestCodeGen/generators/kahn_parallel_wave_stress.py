"""Offline generator for KahnParallelWaveStress (G4, GeneratedUE).

Emits a 64-module layered DAG (4 waves x 16 modules/wave) to stress-test Kahn topological
scheduling, ParallelFor deterministic wave ordering, and burst hot-reload propagation.
"""

from __future__ import annotations

from .common import ThemeOutput, VersionNode, VersionTreeFile


def _build_kahn_64_wave_trees() -> list[VersionTreeFile]:
    files: list[VersionTreeFile] = []
    # Emit 4 wave files x 16 modules = 64 deterministic DAG nodes.
    for wave in range(4):
        nodes: list[VersionNode] = []
        root_tag = f"w{wave}-m0"
        nodes.append(
            VersionNode(
                root_tag,
                f"Wave {wave} anchor module 0.",
                f"int32 KahnW{wave}M0() {{ return {wave * 100}; }}",
                parent=None,
                extra_topics=(f"Wave{wave}", "KahnParallel"),
            )
        )
        for m in range(1, 16):
            tag = f"w{wave}-m{m}"
            nodes.append(
                VersionNode(
                    tag,
                    f"Wave {wave} parallel module {m}.",
                    f"int32 KahnW{wave}M{m}() {{ return KahnW{wave}M0() + {m}; }}",
                    parent=root_tag,
                    extra_topics=(f"Wave{wave}", "KahnParallel"),
                )
            )
        files.append(
            VersionTreeFile(
                filename=f"Wave{wave}_16Modules.as",
                summary=f"Kahn parallel wave {wave} with 16 modules (64-module total stress DAG).",
                nodes=tuple(nodes),
                kind_topic="GeneratedKahnStress",
                extra_topics=("KahnParallelStress", f"Wave{wave}"),
            )
        )
    return files


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="KahnParallelWaveStress",
        summary="64-module 4-wave Kahn parallel scheduling and deterministic burst-reload DAG.",
        version_trees=_build_kahn_64_wave_trees(),
        domain_topic="GeneratedUE",
    )
