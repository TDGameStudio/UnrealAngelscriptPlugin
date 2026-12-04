"""Offline generator for DebuggerSteppingCfg (G5, GeneratedCore).

Emits CFG stepping fixtures with ordered `@breakpoint` and `@point` markers covering:
- Sequential statements (step-over)
- Function call entry/exit (step-into / step-out)
- Branch (if/else) and loop (for/while) stepping paths
"""

from __future__ import annotations

from .common import PositiveCase, PositiveGroup, ThemeOutput, annot_breakpoint, annot_point


def _build_stepping_cfg_group() -> PositiveGroup:
    p_in = annot_point("step_in_body")
    bp_seq = annot_breakpoint("bp_seq_start")
    p_s1 = annot_point("step_seq_1")
    p_s2 = annot_point("step_seq_2")
    bp_loop = annot_breakpoint("bp_loop_entry")
    p_loop = annot_point("step_loop_body")

    helpers = f"""\
int DbgStepCallee(int X)
{{
\t{p_in}
\tint Y = X * 2;
\treturn Y + 1;
}}"""

    cases = (
        PositiveCase(
            "DbgStepSequentialAndCall",
            f"""\
int DbgStepSequentialAndCall()
{{
\t{bp_seq}
\tint A = 10;
\t{p_s1}
\tint B = DbgStepCallee(A);
\t{p_s2}
\treturn A + B;
}}""",
            "31",
        ),
        PositiveCase(
            "DbgStepBranchAndLoop",
            f"""\
int DbgStepBranchAndLoop()
{{
\tint Acc = 0;
\t{bp_loop}
\tfor (int I = 1; I <= 4; ++I)
\t{{
\t\t{p_loop}
\t\tif ((I & 1) == 0) Acc += I * 10;
\t\telse Acc += I;
\t}}
\treturn Acc;
}}""",
            str(1 + 20 + 3 + 40),
        ),
    )
    return PositiveGroup(
        version_tag="dbg-stepping-cfg-points",
        summary="Ordered @breakpoint/@point CFG stepping matrix for step-over, step-into, step-out, and loops.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("Debugger", "DebuggerStepping"),
    )


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="DebuggerSteppingCfg",
        summary="Debugger CFG stepping matrix with deterministic @breakpoint and @point markers.",
        positive_groups=[_build_stepping_cfg_group()],
        domain_topic="GeneratedCore",
    )
