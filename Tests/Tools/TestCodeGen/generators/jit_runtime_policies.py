"""Offline generator for JITRuntimePolicies (G7, GeneratedCore, OptParity).

Emits a 50-function cold/hot mixed call graph per module to stress RuntimeJIT tiering,
hot-threshold promotion, cold-function skipping, and cross-function call chains.
"""

from __future__ import annotations

from .common import PositiveCase, PositiveGroup, ThemeOutput


def _build_runtime_policies_group() -> PositiveGroup:
    helper_lines: list[str] = []
    # 40 cold leaf functions + 10 hot-loop functions = 50 functions
    for i in range(40):
        helper_lines.append(f"int ColdLeaf_{i}(int X) {{ return X + {i + 1}; }}")
    for j in range(10):
        helper_lines.append(
            f"int HotKernel_{j}(int N) {{ int S = 0; for (int K = 0; K < N; ++K) S += (K + {j}); return S; }}"
        )

    cold_sum_terms = " + ".join(f"ColdLeaf_{i}(1)" for i in range(10))
    cold_expected = sum(1 + (i + 1) for i in range(10))
    hot_expected = sum(sum(k + j for k in range(20)) for j in range(5))

    cases = (
        PositiveCase(
            "RuntimeJitColdChain",
            f"""\
int RuntimeJitColdChain()
{{
\treturn {cold_sum_terms};
}}""",
            str(cold_expected),
        ),
        PositiveCase(
            "RuntimeJitHotPromotion",
            """\
int RuntimeJitHotPromotion()
{
\tint Total = 0;
\tfor (int J = 0; J < 1; ++J)
\t{
\t\tTotal += HotKernel_0(20) + HotKernel_1(20) + HotKernel_2(20) + HotKernel_3(20) + HotKernel_4(20);
\t}
\treturn Total;
}""",
            str(hot_expected),
        ),
    )
    return PositiveGroup(
        version_tag="jit-runtime-50fn-hot-cold-mix",
        summary="50-function cold/hot mixed module exercising RuntimeJIT tiering and promotion policies.",
        helpers_code="\n".join(helper_lines),
        cases=cases,
        extra_topics=("JIT", "RuntimeJIT"),
        dual_opt_parity=True,
    )


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="JITRuntimePolicies",
        summary="50-function hot/cold call-graph stress matrix for RuntimeJIT tiering and promotion.",
        positive_groups=[_build_runtime_policies_group()],
        domain_topic="GeneratedCore",
        dual_opt_parity=True,
    )
