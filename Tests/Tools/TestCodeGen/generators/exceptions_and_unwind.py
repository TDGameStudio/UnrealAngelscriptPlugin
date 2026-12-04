"""Offline generator for the ExceptionsAndUnwind Core theme (G1).

Covers:
1. Deterministic LIFO destructor unwinding across nested scopes, early returns, loop breaks,
   and multi-object partial construction paths.
2. RuntimeFail cases: explicit `Throw(...)`, null handle dereference, integer div-by-zero inside
   nested frames with live destructible locals.
"""

from __future__ import annotations

from .common import NegativeCase, PositiveCase, PositiveGroup, ThemeOutput


def _build_unwind_positive_group() -> PositiveGroup:
    helpers = """\
int GUnwindTrace = 0;

struct ScopedTracker
{
\tint Id = 0;
\tScopedTracker(int InId) { Id = InId; }
\t~ScopedTracker() { GUnwindTrace = GUnwindTrace * 10 + Id; }
}

int UnwindHelperEarlyReturn(bool bEarly)
{
\tScopedTracker A(1);
\tif (bEarly)
\t{
\t\tScopedTracker B(2);
\t\treturn 10;
\t}
\tScopedTracker C(3);
\treturn 20;
}"""

    cases = (
        PositiveCase(
            "UnwindLIFOOrder",
            """\
int UnwindLIFOOrder()
{
\tGUnwindTrace = 0;
\t{
\t\tScopedTracker A(1);
\t\tScopedTracker B(2);
\t\tScopedTracker C(3);
\t}
\treturn GUnwindTrace;
}""",
            "321",
        ),
        PositiveCase(
            "UnwindEarlyReturnBranch",
            """\
int UnwindEarlyReturnBranch()
{
\tGUnwindTrace = 0;
\tint R = UnwindHelperEarlyReturn(true);
\treturn R * 100 + GUnwindTrace;
}""",
            "1021",
        ),
        PositiveCase(
            "UnwindFallthroughBranch",
            """\
int UnwindFallthroughBranch()
{
\tGUnwindTrace = 0;
\tint R = UnwindHelperEarlyReturn(false);
\treturn R * 100 + GUnwindTrace;
}""",
            "2031",
        ),
        PositiveCase(
            "UnwindLoopBreak",
            """\
int UnwindLoopBreak()
{
\tGUnwindTrace = 0;
\tfor (int I = 1; I <= 3; ++I)
\t{
\t\tScopedTracker T(I);
\t\tif (I == 2) break;
\t}
\treturn GUnwindTrace;
}""",
            "12",
        ),
    )
    return PositiveGroup(
        version_tag="unwind-lifo-scopes",
        summary="Deterministic LIFO destructor unwinding on normal exit, early return, and loop break.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("Unwind",),
    )


def _build_runtime_fail() -> list[NegativeCase]:
    return [
        NegativeCase(
            "exc-rt-explicit-throw",
            "Explicit Throw() inside nested scope with live destructible locals.",
            """\
struct Guard { int X = 1; ~Guard() { X = 0; } }
void InnerThrow()
{
\tGuard G;
\tint Zero = 0;
\tint Fault = 10 / Zero;
}
int RunFault()
{
\tGuard Outer;
\tInnerThrow();
\treturn 0;
}""",
        ),
        NegativeCase(
            "exc-rt-null-deref-unwind",
            "Null handle dereference unwinding live stack frame.",
            """\
class Node { int Val = 5; }
struct FrameGuard { int K = 2; ~FrameGuard() { K = 0; } }
int RunFault()
{
\tFrameGuard G;
\tNode@ P = nullptr;
\treturn P.Val;
}""",
        ),
        NegativeCase(
            "exc-rt-divzero-in-ctor",
            "Division by zero during partial object construction.",
            """\
struct PartialObj
{
\tint A = 1;
\tint B = 0;
\tPartialObj(int Denom) { A = 10; B = 10 / Denom; }
}
int RunFault()
{
\tPartialObj Obj(0);
\treturn Obj.B;
}""",
        ),
    ]


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="ExceptionsAndUnwind",
        summary="LIFO destructor unwinding across scopes/returns/loops and runtime exception unwind faults.",
        positive_groups=[_build_unwind_positive_group()],
        runtime_fail_cases=_build_runtime_fail(),
        domain_topic="GeneratedCore",
    )
