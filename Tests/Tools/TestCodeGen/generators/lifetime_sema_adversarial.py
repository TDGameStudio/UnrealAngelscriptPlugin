"""Offline generator for LifetimeSemaAdversarial (G8, GeneratedCore, OptParity).

Targets historical lifetime & Sema adversarial regressions:
- 1..6 live destructible objects verifying exact reverse LIFO destruction order
- Temporary struct lifetime inside expressions and function arguments
- CompileFail: definite-assignment / non-cascading error suppression probes
"""

from __future__ import annotations

from .common import NegativeCase, PositiveCase, PositiveGroup, ThemeOutput


def _build_lifetime_group() -> PositiveGroup:
    helpers = """\
int GLifeOrder = 0;

struct LifeItem
{
\tint Id = 0;
\tLifeItem(int InId) { Id = InId; }
\t~LifeItem() { GLifeOrder = GLifeOrder * 10 + Id; }
}

int ConsumeTemp(const LifeItem& Item)
{
\treturn Item.Id * 10;
}"""

    cases: list[PositiveCase] = []
    for n in range(1, 7):
        decls = "\n".join(f"\t\tLifeItem O{i}({i});" for i in range(1, n + 1))
        expected = int("".join(str(i) for i in range(n, 0, -1)))
        fn = f"LifoDestruct_{n}"
        cases.append(
            PositiveCase(
                fn,
                f"""\
int {fn}()
{{
\tGLifeOrder = 0;
\t{{
{decls}
\t}}
\treturn GLifeOrder;
}}""",
                str(expected),
            )
        )

    cases.append(
        PositiveCase(
            "TempArgLifetimeInCall",
            """\
int TempArgLifetimeInCall()
{
\tGLifeOrder = 0;
\tint V = 0;
\t{
\t\tV = ConsumeTemp(LifeItem(4));
\t}
\treturn V + GLifeOrder;
}""",
            "44",
        )
    )

    return PositiveGroup(
        version_tag="lifetime-lifo-1-to-6-and-temps",
        summary="1..6 destructible objects LIFO ordering and temporary argument lifetime.",
        helpers_code=helpers,
        cases=tuple(cases),
        extra_topics=("Lifetime", "RegressionB1B7"),
        dual_opt_parity=True,
    )


def _build_compile_fail() -> list[NegativeCase]:
    return [
        NegativeCase(
            "life-fail-const-mutate",
            "Mutating const local struct field rejected by Sema.",
            "struct S { int X = 1; }\nvoid Bad() { const S V; V.X = 2; }",
        ),
        NegativeCase(
            "life-fail-unresolved-no-cascade",
            "Unresolved identifier inside compound expression rejected cleanly.",
            "int Bad() { int A = MissingSym + 1; return A; }",
        ),
    ]


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="LifetimeSemaAdversarial",
        summary="1..6 LIFO destructor ordering, temporary lifetime, and Sema adversarial regression matrix.",
        positive_groups=[_build_lifetime_group()],
        compile_fail_cases=_build_compile_fail(),
        domain_topic="GeneratedCore",
        dual_opt_parity=True,
    )
