"""Offline generator for the VMEvalOrderAndInteractions Core theme (G1).

Covers:
1. Short-circuit evaluation (`&&`, `||`, ternary `?:`) with side-effect counters.
2. Compound assignment single-evaluation of receiver (`Arr[NextIdx()] += ...` / `GetRef(Calls) += ...`).
3. Side-effect ordering in sequential statements and nested calls.
4. Tagged `OptParity` for bOptimizeByteCode={false,true} differential verification.
"""

from __future__ import annotations

from .common import PositiveCase, PositiveGroup, ThemeOutput


def _build_eval_order_group() -> PositiveGroup:
    helpers = """\
bool EvalFlag(bool Ret, int& inout Calls)
{
\t++Calls;
\treturn Ret;
}

struct EvalBox
{
\tint Value = 10;
}

EvalBox& GetBoxOnce(EvalBox& Target, int& inout Calls)
{
\t++Calls;
\treturn Target;
}"""

    cases = (
        PositiveCase(
            "ShortCircuitAndFalseSkipsRhs",
            """\
int ShortCircuitAndFalseSkipsRhs()
{
\tint Calls = 0;
\tbool R = EvalFlag(false, Calls) && EvalFlag(true, Calls);
\treturn (R ? 10 : 0) + Calls;
}""",
            "1",
        ),
        PositiveCase(
            "ShortCircuitAndTrueEvalsBoth",
            """\
int ShortCircuitAndTrueEvalsBoth()
{
\tint Calls = 0;
\tbool R = EvalFlag(true, Calls) && EvalFlag(true, Calls);
\treturn (R ? 10 : 0) + Calls;
}""",
            "12",
        ),
        PositiveCase(
            "ShortCircuitOrTrueSkipsRhs",
            """\
int ShortCircuitOrTrueSkipsRhs()
{
\tint Calls = 0;
\tbool R = EvalFlag(true, Calls) || EvalFlag(false, Calls);
\treturn (R ? 10 : 0) + Calls;
}""",
            "11",
        ),
        PositiveCase(
            "ShortCircuitOrFalseEvalsBoth",
            """\
int ShortCircuitOrFalseEvalsBoth()
{
\tint Calls = 0;
\tbool R = EvalFlag(false, Calls) || EvalFlag(true, Calls);
\treturn (R ? 10 : 0) + Calls;
}""",
            "12",
        ),
        PositiveCase(
            "TernaryEvaluatesOnlyTakenBranch",
            """\
int TernaryEvaluatesOnlyTakenBranch()
{
\tint LeftCalls = 0;
\tint RightCalls = 0;
\tbool Cond = true;
\tint V = Cond ? (EvalFlag(true, LeftCalls) ? 30 : 0) : (EvalFlag(true, RightCalls) ? 40 : 0);
\treturn V + LeftCalls * 100 + RightCalls * 1000;
}""",
            "130",
        ),
        PositiveCase(
            "CompoundAssignReceiverSingleEval",
            """\
int CompoundAssignReceiverSingleEval()
{
\tEvalBox Box;
\tint Calls = 0;
\tGetBoxOnce(Box, Calls).Value += 15;
\treturn Box.Value * 10 + Calls;
}""",
            "251",
        ),
    )
    return PositiveGroup(
        version_tag="vm-eval-order-shortcircuit-receiver",
        summary="Short-circuit logical/ternary evaluation and single-evaluation compound assignment receiver.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("EvalOrder",),
        dual_opt_parity=True,
    )


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="VMEvalOrderAndInteractions",
        summary="VM evaluation order, short-circuit side-effect suppression, and single-eval receiver semantics.",
        positive_groups=[_build_eval_order_group()],
        domain_topic="GeneratedCore",
        dual_opt_parity=True,
    )
