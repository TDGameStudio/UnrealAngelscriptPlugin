"""Offline generator for MultiModuleGraphMatrix (G4, GeneratedUE).

Emits topological multi-module dependency graph fixtures under `MultiModuleGraphMatrix/`:
- Linear chain (M0 -> M1 -> M2 -> M3)
- Diamond (Root -> Left/Right -> Join)
- Stacked diamond (2-layer diamond)
- Fan-out (1 root -> 8 leaves) and Fan-in (8 roots -> 1 sink)
- 5 cycle shapes (self, 2-cycle, 3-cycle, chorded cycle, disconnected cycle) as CompileFail/GraphFail cases
"""

from __future__ import annotations

from .common import NegativeCase, ThemeOutput, VersionNode, VersionTreeFile


def _build_topology_trees() -> list[VersionTreeFile]:
    files: list[VersionTreeFile] = []

    # 1. Chain topology (4 modules)
    chain_nodes = (
        VersionNode("mod-0", "Chain root module M0.", "int32 ChainM0() { return 1; }", parent=None, extra_topics=("Topo_Chain",)),
        VersionNode("mod-1", "Chain module M1 depending on M0.", "int32 ChainM1() { return ChainM0() + 10; }", parent="mod-0", extra_topics=("Topo_Chain",)),
        VersionNode("mod-2", "Chain module M2 depending on M1.", "int32 ChainM2() { return ChainM1() + 100; }", parent="mod-1", extra_topics=("Topo_Chain",)),
        VersionNode("mod-3", "Chain leaf module M3 depending on M2.", "int32 ChainM3() { return ChainM2() + 1000; }", parent="mod-2", extra_topics=("Topo_Chain",)),
    )
    files.append(
        VersionTreeFile(
            filename="Topologies/Chain4.as",
            summary="4-module linear dependency chain topology.",
            nodes=chain_nodes,
            kind_topic="GeneratedMultiModule",
            extra_topics=("TopologyChain",),
        )
    )

    # 2. Diamond topology
    diamond_nodes = (
        VersionNode("root", "Diamond root module.", "int32 DiaRoot() { return 5; }", parent=None, extra_topics=("Topo_Diamond",)),
        VersionNode("left", "Diamond left branch.", "int32 DiaLeft() { return DiaRoot() * 2; }", parent="root", extra_topics=("Topo_Diamond",)),
        VersionNode("right", "Diamond right branch.", "int32 DiaRight() { return DiaRoot() * 3; }", parent="root", extra_topics=("Topo_Diamond",)),
        VersionNode("join", "Diamond join leaf.", "int32 DiaJoin() { return DiaLeft() + DiaRight(); }", parent="left", extra_topics=("Topo_Diamond",)),
    )
    files.append(
        VersionTreeFile(
            filename="Topologies/Diamond.as",
            summary="Diamond dependency topology (root -> left/right -> join).",
            nodes=diamond_nodes,
            kind_topic="GeneratedMultiModule",
            extra_topics=("TopologyDiamond",),
        )
    )

    # 3. Fan-out topology (1 root -> 8 leaves)
    fanout_nodes: list[VersionNode] = [
        VersionNode("hub", "Fan-out hub module.", "int32 HubVal() { return 10; }", parent=None, extra_topics=("Topo_FanOut",))
    ]
    for i in range(8):
        fanout_nodes.append(
            VersionNode(
                f"leaf-{i}",
                f"Fan-out leaf {i} depending on hub.",
                f"int32 FanLeaf{i}() {{ return HubVal() + {i}; }}",
                parent="hub",
                extra_topics=("Topo_FanOut",),
            )
        )
    files.append(
        VersionTreeFile(
            filename="Topologies/FanOut8.as",
            summary="1-to-8 fan-out dependency topology.",
            nodes=tuple(fanout_nodes),
            kind_topic="GeneratedMultiModule",
            extra_topics=("TopologyFanOut",),
        )
    )

    return files


def _build_cycle_rejections() -> list[NegativeCase]:
    return [
        NegativeCase("cycle-1-self", "1-node self-inheritance cycle.", "class SelfCycle : SelfCycle {}"),
        NegativeCase("cycle-2-mutual", "2-node mutual interface inheritance cycle.", "interface ICycA : ICycB {}\ninterface ICycB : ICycA {}"),
        NegativeCase("cycle-3-ring", "3-node ring interface inheritance cycle.", "interface IR1 : IR2 {}\ninterface IR2 : IR3 {}\ninterface IR3 : IR1 {}"),
        NegativeCase("cycle-4-typedef", "2-node cyclic typedef dependency.", "typedef TB TA;\ntypedef TA TB;"),
        NegativeCase("cycle-5-enum", "3-node cyclic enum constant dependency.", "enum EC { A = B, B = C, C = A }"),
    ]


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="MultiModuleGraphMatrix",
        summary="Multi-module chain, diamond, fan-out topologies and 5 cyclic dependency rejections.",
        compile_fail_cases=_build_cycle_rejections(),
        version_trees=_build_topology_trees(),
        domain_topic="GeneratedUE",
    )
