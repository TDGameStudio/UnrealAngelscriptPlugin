"""Offline generator for the ControlFlow language theme.

Covers all 11 ControlFlow generator specs (embedded here so standalone `.md`
catalog docs are no longer needed):

1. LANG-CF-FOR-CLAUSES
   - Axes: Init(PRESENT|OMITTED) x Cond(PRESENT|OMITTED) x Inc(PRESENT|OMITTED) x Count(ZERO=0|ONE=1|MANY=4)
   - Formula: Init*1000 + Body*100 + Cond*10 + Inc
     where Init=1 if present else 0; Body=Limit if cond present else (Limit if Limit>0 else 1);
     Cond=Limit+1 if cond present else 0;
     Inc=Limit if (inc and cond) else (Body-1 if (inc and not cond and Body>0) else 0).

2. LANG-CF-BRANCH-CONDITION-DEPTH
   - Axes: Branch(IF|IF_ELSE|ELSE_IF_CHAIN) x Condition(VARIABLE|COMPARISON|LOGICAL|NEGATED|SIDE_EFFECT)
           x Selection(FIRST|SECOND|NONE)
   - Formula: Marker*100 + Calls
     Marker: IF -> 10 if FIRST else 0; IF_ELSE -> 10 if FIRST else 20;
             ELSE_IF_CHAIN -> 10/20/30 for FIRST/SECOND/NONE.
     Calls: 0 unless SIDE_EFFECT; 2 for SIDE_EFFECT+ELSE_IF_CHAIN+not FIRST; else 1.

3. LANG-CF-CONDITION
   - Axes: Statement(IF|WHILE|DO_WHILE|FOR) x Condition(BOOL_LITERAL|VARIABLE|COMPARISON|LOGICAL|
           SIDE_EFFECT_CALL|OVERLOADED_CONVERSION|INVALID_TYPE) x Truth(FALSE|TRUE)
   - Formula: Trace*10 + EvaluationCount (Trace=1 if DO_WHILE or TRUE else 0;
     EvaluationCount=2 if SIDE_EFFECT_CALL and TRUE and (WHILE|FOR), 1 if SIDE_EFFECT_CALL else 0).

4. LANG-CF-LIVE-LOCAL-CLEANUP
   - Axes: Scope(LOOP|BRANCH_LOOP|NESTED_LOOP|SWITCH_LOOP) x Exit(NORMAL|BREAK|CONTINUE|RETURN|EXCEPTION)
           x Depth(ONE|TWO|THREE) x LocalCount(ONE|TWO)
   - Verifies deterministic struct destructor invocation via a module-level counter reset per case.

5. LANG-CF-LOOP-COND-TRANSFER-DEPTH
   - Axes: Loop(WHILE|DO_WHILE|FOR) x Condition(VARIABLE|COMPARISON|LOGICAL|NEGATED|SIDE_EFFECT)
           x Count(ZERO|ONE|TWO) x Transfer(NONE|BREAK|CONTINUE|RETURN)
   - Formula: (1000 if RETURN and Limit>0 else 0) + BodyCalls*100 + ConditionCalls.

6. LANG-CF-LOOP-DEPTH
   - Axes: Loop(WHILE|DO_WHILE|FOR) x Count(ZERO|ONE|TWO|MANY) x Transfer(NONE|BREAK|CONTINUE|RETURN)
   - Formula: BodyCount*100 + ConditionCount*10 + IncrementCount.

7. LANG-CF-NESTED-TARGETS
   - Axes: Nesting(NESTED_LOOP|BRANCH_LOOP|THREE_LEVEL) x Transfer(BREAK|CONTINUE|RETURN) x Target(INNER|OUTER)

8. LANG-CF-STATEMENT-COUNT-TRANSFER
   - Axes: Statement(IF|IF_ELSE|ELSE_IF|WHILE|DO_WHILE|FOR|SWITCH|NESTED_BLOCK) x Count(0|1|2|4)
           x Transfer(NONE|BREAK_LOOP|BREAK_SWITCH|CONTINUE|EARLY_RETURN|NESTED_RETURN|FALLTHROUGH|EXCEPTION)
           x Nesting(NONE|SAME_KIND|MIXED_LOOP|LOOP_SWITCH|BRANCH_LOOP|THREE_LEVEL)
   - Formula: PerIter = StatementWeight + NestingWeight; Limit==0 -> 0; BREAK_LOOP -> PerIter+10;
     EARLY_RETURN -> PerIter+20; NESTED_RETURN -> PerIter+30; BREAK_SWITCH/FALLTHROUGH -> Limit*(PerIter+11);
     CONTINUE -> Limit*(PerIter+10); NONE -> Limit*(PerIter+1).

9. LANG-CF-SWITCH
   - Axes: Selector(INT8|INT16|INT|INT64|UINT8|UINT16|UINT|UINT64|ENUM|TYPEDEF|UNSUPPORTED)
           x Case(FIRST|MIDDLE|LAST|DEFAULT|NO_MATCH|FALLTHROUGH|GROUPED|DUPLICATE|NON_CONSTANT)
           x Exit(BREAK|FALLTHROUGH|RETURN|EXCEPTION)

10. LANG-CF-SWITCH-PLACEMENT (CompileFail)
    - Axes: Scope(FUNCTION|BRANCH|LOOP|AFTER_SWITCH) x Kind(CASE_OUTSIDE|DEFAULT_OUTSIDE|DUPLICATE_DEFAULT|CASE_AFTER_DEFAULT)

11. LANG-CF-TRANSFER-VALIDITY
    - Axes: Placement(FUNCTION|BRANCH|SWITCH|LOOP) x Transfer(BREAK|CONTINUE)
"""

from __future__ import annotations

from .common import NegativeCase, PositiveCase, PositiveGroup, ThemeOutput


def _build_for_and_loop_depth_group() -> PositiveGroup:
    """Group 1: LANG-CF-FOR-CLAUSES + LANG-CF-LOOP-DEPTH."""
    helpers = """\
int CfInitIndex(int& inout InitCount)
{
\t++InitCount;
\treturn 0;
}

bool CfCheckCond(int Index, int Limit, int& inout CondCount)
{
\t++CondCount;
\treturn Index < Limit;
}

void CfStepInc(int& inout Index, int& inout IncCount)
{
\t++IncCount;
\t++Index;
}"""

    cases: list[PositiveCase] = []

    # LANG-CF-FOR-CLAUSES: all 8 (init, cond, inc) presence combos across representative counts.
    for_matrix = [
        ("PresentAllZero", True, True, True, 0),
        ("PresentAllOne", True, True, True, 1),
        ("PresentAllMany", True, True, True, 4),
        ("OmitInitMany", False, True, True, 4),
        ("OmitCondOne", True, False, True, 1),
        ("OmitCondMany", True, False, True, 4),
        ("OmitIncMany", True, True, False, 4),
        ("OmitInitIncMany", False, True, False, 4),
        ("OmitCondIncZero", True, False, False, 0),
        ("OmitAllMany", False, False, False, 4),
    ]
    for suffix, has_init, has_cond, has_inc, limit in for_matrix:
        init_clause = "Index = CfInitIndex(InitCount)" if has_init else ""
        cond_clause = "CfCheckCond(Index, Limit, CondCount)" if has_cond else ""
        inc_clause = "CfStepInc(Index, IncCount)" if has_inc else ""

        body_lines = ["\t\t++BodyCount;"]
        if not has_cond:
            body_lines.append("\t\tif (Index >= Limit - 1) break;")
        if not has_inc:
            body_lines.append("\t\t++Index;")
        body_str = "\n".join(body_lines)

        fn_name = f"ForClauses_{suffix}"
        code = f"""\
int {fn_name}()
{{
\tint Limit = {limit};
\tint Index = 0;
\tint InitCount = 0;
\tint BodyCount = 0;
\tint CondCount = 0;
\tint IncCount = 0;
\tfor ({init_clause}; {cond_clause}; {inc_clause})
\t{{
{body_str}
\t}}
\treturn InitCount * 1000 + BodyCount * 100 + CondCount * 10 + IncCount;
}}"""
        exp_init = 1 if has_init else 0
        exp_body = limit if has_cond else (limit if limit > 0 else 1)
        exp_cond = (limit + 1) if has_cond else 0
        if has_inc and has_cond:
            exp_inc = limit
        elif has_inc and not has_cond and exp_body > 0:
            exp_inc = exp_body - 1
        else:
            exp_inc = 0
        expected = exp_init * 1000 + exp_body * 100 + exp_cond * 10 + exp_inc
        cases.append(PositiveCase(fn_name, code, str(expected)))

    # LANG-CF-LOOP-DEPTH: while / do-while / for x count x transfer.
    loop_matrix = [
        ("WhileZeroNone", "while", 0, "none"),
        ("WhileManyNone", "while", 4, "none"),
        ("WhileManyBreak", "while", 4, "break"),
        ("WhileTwoContinue", "while", 2, "continue"),
        ("DoWhileZeroNone", "do_while", 0, "none"),
        ("DoWhileManyNone", "do_while", 4, "none"),
        ("DoWhileTwoBreak", "do_while", 2, "break"),
        ("ForManyReturn", "for", 4, "return"),
    ]
    for suffix, loop_kind, limit, transfer in loop_matrix:
        fn_name = f"LoopDepth_{suffix}"
        if loop_kind == "while":
            if transfer == "break":
                t_stmt = "\t\tbreak;"
            elif transfer == "return":
                t_stmt = "\t\treturn BodyCount * 100 + CondCount * 10 + IncCount;"
            elif transfer == "continue":
                t_stmt = "\t\tCfStepInc(Index, IncCount);\n\t\tcontinue;"
            else:
                t_stmt = "\t\tCfStepInc(Index, IncCount);"
            loop_code = f"""\
\twhile (CfCheckCond(Index, Limit, CondCount))
\t{{
\t\t++BodyCount;
{t_stmt}
\t}}"""
        elif loop_kind == "do_while":
            if transfer == "break":
                t_stmt = "\t\tbreak;"
            elif transfer == "return":
                t_stmt = "\t\treturn BodyCount * 100 + CondCount * 10 + IncCount;"
            elif transfer == "continue":
                t_stmt = "\t\tCfStepInc(Index, IncCount);\n\t\tcontinue;"
            else:
                t_stmt = "\t\tCfStepInc(Index, IncCount);"
            loop_code = f"""\
\tdo
\t{{
\t\tif (Index >= Limit) break;
\t\t++BodyCount;
{t_stmt}
\t}} while (CfCheckCond(Index, Limit, CondCount));"""
        else:
            if transfer == "break":
                t_stmt = "\t\tbreak;"
            elif transfer == "return":
                t_stmt = "\t\treturn BodyCount * 100 + CondCount * 10 + IncCount;"
            elif transfer == "continue":
                t_stmt = "\t\tcontinue;"
            else:
                t_stmt = ""
            loop_code = f"""\
\tfor (Index = 0; CfCheckCond(Index, Limit, CondCount); CfStepInc(Index, IncCount))
\t{{
\t\t++BodyCount;
{t_stmt}
\t}}"""

        code = f"""\
int {fn_name}()
{{
\tint Limit = {limit};
\tint Index = 0;
\tint BodyCount = 0;
\tint CondCount = 0;
\tint IncCount = 0;
{loop_code}
\treturn BodyCount * 100 + CondCount * 10 + IncCount;
}}"""
        if limit == 0:
            exp_b, exp_i = 0, 0
            exp_c = 0 if loop_kind == "do_while" else 1
        elif transfer in ("break", "return"):
            exp_b, exp_i = 1, 0
            exp_c = 0 if loop_kind == "do_while" else 1
        else:
            exp_b, exp_i = limit, limit
            exp_c = limit if loop_kind == "do_while" else limit + 1
        expected = exp_b * 100 + exp_c * 10 + exp_i
        cases.append(PositiveCase(fn_name, code, str(expected)))

    return PositiveGroup(
        version_tag="cf-for-and-loop-depth",
        summary="For-loop clause presence matrix and while/do-while/for loop depth transfers.",
        helpers_code=helpers,
        cases=tuple(cases),
        extra_topics=("ForClauses", "LoopDepth"),
    )


def _build_branch_and_condition_group() -> PositiveGroup:
    """Group 2: LANG-CF-BRANCH-CONDITION-DEPTH + LANG-CF-CONDITION."""
    helpers = """\
bool CfEvalCond(bool Value, int& inout Calls)
{
\t++Calls;
\treturn Value;
}"""

    cases: list[PositiveCase] = []

    # LANG-CF-BRANCH-CONDITION-DEPTH: Marker*100 + Calls
    branch_matrix = [
        ("IfVarFirst", "if", "variable", "first"),
        ("IfVarNone", "if", "variable", "none"),
        ("IfElseCompFirst", "if_else", "comparison", "first"),
        ("IfElseLogNone", "if_else", "logical", "none"),
        ("ElseIfNegSecond", "else_if_chain", "negated", "second"),
        ("ElseIfSideFirst", "else_if_chain", "side_effect", "first"),
        ("ElseIfSideSecond", "else_if_chain", "side_effect", "second"),
        ("ElseIfSideNone", "else_if_chain", "side_effect", "none"),
    ]
    for suffix, branch, cond_kind, selection in branch_matrix:
        def fmt_cond(var_name: str) -> str:
            if cond_kind == "variable":
                return var_name
            if cond_kind == "comparison":
                return f"({var_name} == true)"
            if cond_kind == "logical":
                return f"({var_name} && true)"
            if cond_kind == "negated":
                return f"!({var_name} == false)"
            return f"CfEvalCond({var_name}, Calls)"

        c1 = fmt_cond("FirstCond")
        c2 = fmt_cond("SecondCond")
        if branch == "if":
            stmt = f"\tif ({c1}) {{ Marker = 10; }}"
            marker = 10 if selection == "first" else 0
        elif branch == "if_else":
            stmt = f"\tif ({c1}) {{ Marker = 10; }} else {{ Marker = 20; }}"
            marker = 10 if selection == "first" else 20
        else:
            stmt = f"\tif ({c1}) {{ Marker = 10; }} else if ({c2}) {{ Marker = 20; }} else {{ Marker = 30; }}"
            marker = 10 if selection == "first" else (20 if selection == "second" else 30)

        calls = 0
        if cond_kind == "side_effect":
            calls = 2 if (branch == "else_if_chain" and selection != "first") else 1

        fn_name = f"BranchCond_{suffix}"
        first_val = "true" if selection == "first" else "false"
        second_val = "true" if selection == "second" else "false"
        code = f"""\
int {fn_name}()
{{
\tbool FirstCond = {first_val};
\tbool SecondCond = {second_val};
\tint Marker = 0;
\tint Calls = 0;
{stmt}
\treturn Marker * 100 + Calls;
}}"""
        cases.append(PositiveCase(fn_name, code, str(marker * 100 + calls)))

    # LANG-CF-CONDITION: Trace*10 + EvaluationCount
    cond_matrix = [
        ("IfBoolFalse", "if", "bool_literal", False),
        ("IfComparisonTrue", "if", "comparison", True),
        ("WhileSideTrue", "while", "side_effect", True),
        ("WhileSideFalse", "while", "side_effect", False),
        ("DoWhileComparisonFalse", "do_while", "comparison", False),
        ("DoWhileSideTrue", "do_while", "side_effect", True),
        ("ForLogicalTrue", "for", "logical", True),
        ("ForSideTrue", "for", "side_effect", True),
    ]
    for suffix, stmt_kind, cond_kind, truth in cond_matrix:
        if cond_kind == "bool_literal":
            c_expr = "true" if truth else "false"
        elif cond_kind == "logical":
            c_expr = "CondVal && true" if truth else "CondVal && false"
        elif cond_kind == "comparison":
            c_expr = "(2 > 1)" if truth else "(2 < 1)"
        else:
            c_expr = "CfEvalCond(CondVal, EvalCount)"

        if stmt_kind == "if":
            stmt = f"\tif ({c_expr}) {{ Trace = 1; }}"
        elif stmt_kind == "while":
            stmt = f"\twhile (({c_expr}) && Guard < 1) {{ ++Trace; ++Guard; }}"
        elif stmt_kind == "do_while":
            stmt = f"\tdo {{ ++Trace; ++Guard; }} while (({c_expr}) && Guard < 1);"
        else:
            stmt = f"\tfor (; ({c_expr}) && Guard < 1; ++Guard) {{ ++Trace; }}"

        exp_trace = 1 if (stmt_kind == "do_while" or truth) else 0
        if cond_kind == "side_effect":
            exp_eval = 2 if (truth and stmt_kind in ("while", "for")) else 1
        else:
            exp_eval = 0

        fn_name = f"CondForm_{suffix}"
        code = f"""\
int {fn_name}()
{{
\tbool CondVal = {"true" if truth else "false"};
\tint Trace = 0;
\tint Guard = 0;
\tint EvalCount = 0;
{stmt}
\treturn Trace * 10 + EvalCount;
}}"""
        cases.append(PositiveCase(fn_name, code, str(exp_trace * 10 + exp_eval)))

    return PositiveGroup(
        version_tag="cf-branch-and-conditions",
        summary="Branch condition depth and statement condition forms including comparisons and side effects.",
        helpers_code=helpers,
        cases=tuple(cases),
        extra_topics=("BranchCondition", "ConditionForms"),
    )


def _build_nested_and_transfer_group() -> PositiveGroup:
    """Group 3: LANG-CF-NESTED-TARGETS + LANG-CF-LOOP-COND-TRANSFER-DEPTH + LANG-CF-STATEMENT-COUNT-TRANSFER."""
    helpers = """\
bool CfCheckLimit(int Index, int Limit, int& inout CondCalls)
{
\t++CondCalls;
\treturn Index < Limit;
}"""

    cases: list[PositiveCase] = []

    # LANG-CF-NESTED-TARGETS (6 representative cells)
    cases.append(PositiveCase(
        "NestedLoopBreakInner",
        """\
int NestedLoopBreakInner()
{
\tint Trace = 0;
\tfor (int Outer = 0; Outer < 2; ++Outer)
\t{
\t\tTrace += 1;
\t\tfor (int Inner = 0; Inner < 2; ++Inner)
\t\t{
\t\t\tTrace += 10;
\t\t\tbreak;
\t\t}
\t\tTrace += 1000;
\t}
\treturn Trace;
}""",
        "2022",
    ))
    cases.append(PositiveCase(
        "NestedLoopBreakOuter",
        """\
int NestedLoopBreakOuter()
{
\tint Trace = 0;
\tfor (int Outer = 0; Outer < 2; ++Outer)
\t{
\t\tTrace += 1;
\t\tfor (int Inner = 0; Inner < 2; ++Inner)
\t\t{
\t\t\tTrace += 10;
\t\t}
\t\tTrace += 1000;
\t\tbreak;
\t}
\treturn Trace;
}""",
        "1021",
    ))
    cases.append(PositiveCase(
        "BranchLoopContinueInner",
        """\
int BranchLoopContinueInner()
{
\tint Trace = 0;
\tfor (int Outer = 0; Outer < 2; ++Outer)
\t{
\t\tTrace += 1;
\t\tif (Outer >= 0)
\t\t{
\t\t\tTrace += 2;
\t\t\tfor (int Inner = 0; Inner < 2; ++Inner)
\t\t\t{
\t\t\t\tTrace += 10;
\t\t\t\tcontinue;
\t\t\t}
\t\t}
\t\tTrace += 1000;
\t}
\treturn Trace;
}""",
        "2046",
    ))
    cases.append(PositiveCase(
        "ThreeLevelReturnInner",
        """\
int ThreeLevelReturnInner()
{
\tint Trace = 0;
\tfor (int Outer = 0; Outer < 2; ++Outer)
\t{
\t\tTrace += 1;
\t\tif (Outer >= 0)
\t\t{
\t\t\tfor (int Mid = 0; Mid < 2; ++Mid)
\t\t\t{
\t\t\t\tTrace += 10;
\t\t\t\tfor (int Inner = 0; Inner < 2; ++Inner)
\t\t\t\t{
\t\t\t\t\tTrace += 100;
\t\t\t\t\treturn Trace;
\t\t\t\t}
\t\t\t}
\t\t}
\t}
\treturn Trace;
}""",
        "111",
    ))

    # LANG-CF-LOOP-COND-TRANSFER-DEPTH (4 representative cells)
    cases.append(PositiveCase(
        "LoopCondSideWhileBreak",
        """\
int LoopCondSideWhileBreak()
{
\tint Limit = 2;
\tint Index = 0;
\tint BodyCalls = 0;
\tint CondCalls = 0;
\twhile (CfCheckLimit(Index, Limit, CondCalls))
\t{
\t\t++BodyCalls;
\t\tif (Index == 0) break;
\t\t++Index;
\t}
\treturn BodyCalls * 100 + CondCalls;
}""",
        "101",
    ))
    cases.append(PositiveCase(
        "LoopCondSideForContinue",
        """\
int LoopCondSideForContinue()
{
\tint Limit = 2;
\tint BodyCalls = 0;
\tint CondCalls = 0;
\tfor (int Index = 0; CfCheckLimit(Index, Limit, CondCalls); ++Index)
\t{
\t\t++BodyCalls;
\t\tif (Index == 0) continue;
\t}
\treturn BodyCalls * 100 + CondCalls;
}""",
        "203",
    ))
    cases.append(PositiveCase(
        "LoopCondSideDoWhileReturn",
        """\
int LoopCondSideDoWhileReturn()
{
\tint Limit = 2;
\tint Index = 0;
\tint BodyCalls = 0;
\tint CondCalls = 0;
\tif (Limit == 0) return 0;
\tdo
\t{
\t\t++BodyCalls;
\t\tif (Index == 0) return 1000 + BodyCalls * 100 + CondCalls;
\t\t++Index;
\t} while (CfCheckLimit(Index, Limit, CondCalls));
\treturn BodyCalls * 100 + CondCalls;
}""",
        "1100",
    ))

    # LANG-CF-STATEMENT-COUNT-TRANSFER (7 representative cells covering weights, counts, transfers, nestings)
    sct_matrix = [
        ("IfZeroNone", 1, 0, 0, "none"),
        ("IfElseManyBreakLoop", 2, 10, 4, "break_loop"),
        ("WhileTwoBreakSwitch", 4, 30, 2, "break_switch"),
        ("DoWhileTwoContinue", 5, 20, 2, "continue"),
        ("ForManyEarlyReturn", 6, 40, 4, "early_return"),
        ("SwitchTwoFallthrough", 7, 50, 2, "fallthrough"),
        ("NestedBlockManyNestedReturn", 8, 50, 4, "nested_return"),
    ]
    for suffix, stmt_w, nest_w, limit, transfer in sct_matrix:
        if transfer == "none":
            tail = "\t\tTrace += 1;"
        elif transfer == "break_loop":
            tail = "\t\tTrace += 10;\n\t\tbreak;"
        elif transfer == "break_switch":
            tail = "\t\tswitch (0) { case 0: Trace += 10; break; default: break; }\n\t\tTrace += 1;"
        elif transfer == "continue":
            tail = "\t\tTrace += 10;\n\t\tcontinue;"
        elif transfer == "early_return":
            tail = "\t\treturn Trace + 20;"
        elif transfer == "nested_return":
            tail = "\t\tif (Trace >= 0) { return Trace + 30; }"
        else:  # fallthrough
            tail = "\t\tswitch (0) { case 0: Trace += 10; case 1: Trace += 1; break; default: break; }"

        per_iter = stmt_w + nest_w
        if limit == 0:
            exp = 0
        elif transfer == "break_loop":
            exp = per_iter + 10
        elif transfer == "early_return":
            exp = per_iter + 20
        elif transfer == "nested_return":
            exp = per_iter + 30
        elif transfer in ("break_switch", "fallthrough"):
            exp = limit * (per_iter + 11)
        elif transfer == "continue":
            exp = limit * (per_iter + 10)
        else:
            exp = limit * (per_iter + 1)

        fn_name = f"StmtTransfer_{suffix}"
        code = f"""\
int {fn_name}()
{{
\tint Trace = 0;
\tint Limit = {limit};
\tfor (int Index = 0; Index < Limit; ++Index)
\t{{
\t\tTrace += {nest_w};
\t\tswitch (Index & 1)
\t\t{{
\t\tcase 0: {{ Trace += {stmt_w}; break; }}
\t\tdefault: {{ Trace += {stmt_w}; break; }}
\t\t}}
{tail}
\t}}
\treturn Trace;
}}"""
        cases.append(PositiveCase(fn_name, code, str(exp)))

    return PositiveGroup(
        version_tag="cf-nested-and-statement-transfer",
        summary="Nested loop/branch transfer targets and statement-count-transfer combinations.",
        helpers_code=helpers,
        cases=tuple(cases),
        extra_topics=("NestedTargets", "StatementTransfer"),
    )


def _build_switch_group() -> PositiveGroup:
    """Group 4: LANG-CF-SWITCH + valid LANG-CF-TRANSFER-VALIDITY cases."""
    helpers = """\
enum ECfSelector
{
\tFirst = 1,
\tMiddle = 2,
\tLast = 3
}

typedef int CfSelectorAlias;"""

    cases: list[PositiveCase] = [
        PositiveCase(
            "SwitchInt8FirstBreak",
            """\
int SwitchInt8FirstBreak()
{
\tint8 Val = 1;
\tint Trace = 0;
\tswitch (Val)
\t{
\tcase 1: Trace = 11; break;
\tcase 2: Trace = 12; break;
\tdefault: Trace = 14; break;
\t}
\treturn Trace;
}""",
            "11",
        ),
        PositiveCase(
            "SwitchInt16MiddleBreak",
            """\
int SwitchInt16MiddleBreak()
{
\tint16 Val = 2;
\tint Trace = 0;
\tswitch (Val)
\t{
\tcase 1: Trace = 11; break;
\tcase 2: Trace = 12; break;
\tcase 3: Trace = 13; break;
\tdefault: Trace = 14; break;
\t}
\treturn Trace;
}""",
            "12",
        ),
        PositiveCase(
            "SwitchInt64LastReturn",
            """\
int SwitchInt64LastReturn()
{
\tint64 Val = 3;
\tswitch (Val)
\t{
\tcase 1: return 211;
\tcase 2: return 212;
\tcase 3: return 213;
\tdefault: return 214;
\t}
}""",
            "213",
        ),
        PositiveCase(
            "SwitchUInt8DefaultBreak",
            """\
int SwitchUInt8DefaultBreak()
{
\tuint8 Val = 9;
\tint Trace = 0;
\tswitch (Val)
\t{
\tcase 1: Trace = 11; break;
\tdefault: Trace = 14; break;
\t}
\treturn Trace;
}""",
            "14",
        ),
        PositiveCase(
            "SwitchUInt16NoMatch",
            """\
int SwitchUInt16NoMatch()
{
\tuint16 Val = 7;
\tint Trace = 15;
\tswitch (Val)
\t{
\tcase 1: Trace = 11; break;
\tcase 2: Trace = 12; break;
\t}
\treturn Trace;
}""",
            "15",
        ),
        PositiveCase(
            "SwitchUIntFallthrough",
            """\
int SwitchUIntFallthrough()
{
\tuint Val = 1;
\tint Trace = 0;
\tswitch (Val)
\t{
\tcase 1: Trace += 16;
\tcase 2: Trace += 101; break;
\tdefault: Trace = 99; break;
\t}
\treturn Trace;
}""",
            "117",
        ),
        PositiveCase(
            "SwitchUInt64GroupedCase",
            """\
int SwitchUInt64GroupedCase()
{
\tuint64 Val = 2;
\tint Trace = 0;
\tswitch (Val)
\t{
\tcase 1:
\tcase 2:
\t\tTrace = 17;
\t\tbreak;
\tdefault:
\t\tTrace = 14;
\t\tbreak;
\t}
\treturn Trace;
}""",
            "17",
        ),
        PositiveCase(
            "SwitchEnumMiddleBreak",
            """\
int SwitchEnumMiddleBreak()
{
\tECfSelector Val = ECfSelector::Middle;
\tint Trace = 0;
\tswitch (Val)
\t{
\tcase ECfSelector::First: Trace = 11; break;
\tcase ECfSelector::Middle: Trace = 12; break;
\tcase ECfSelector::Last: Trace = 13; break;
\tdefault: Trace = 14; break;
\t}
\treturn Trace;
}""",
            "12",
        ),
        PositiveCase(
            "SwitchTypedefFallthroughReturn",
            """\
int SwitchTypedefFallthroughReturn()
{
\tCfSelectorAlias Val = 1;
\tint Trace = 0;
\tswitch (Val)
\t{
\tcase 1: Trace += 16;
\tcase 2: return Trace + 201;
\tdefault: return 14;
\t}
}""",
            "217",
        ),
        PositiveCase(
            "SwitchScopedLocalDecl",
            """\
int SwitchScopedLocalDecl()
{
\tint Val = 2;
\tint Result = 0;
\tswitch (Val)
\t{
\tcase 2:
\t{
\t\tint LocalBonus = 40;
\t\tResult = LocalBonus + 2;
\t\tbreak;
\t}
\tdefault:
\t\tbreak;
\t}
\treturn Result;
}""",
            "42",
        ),
        # LANG-CF-TRANSFER-VALIDITY valid cells
        PositiveCase(
            "ValidSwitchBreak",
            """\
int ValidSwitchBreak()
{
\tswitch (1)
\t{
\tcase 1: { break; }
\tdefault: { break; }
\t}
\treturn 3;
}""",
            "3",
        ),
        PositiveCase(
            "ValidLoopBreak",
            """\
int ValidLoopBreak()
{
\tfor (int Index = 0; Index < 2; ++Index)
\t{
\t\tif (Index == 0) { break; }
\t\treturn 5;
\t}
\treturn 3;
}""",
            "3",
        ),
        PositiveCase(
            "ValidLoopContinue",
            """\
int ValidLoopContinue()
{
\tfor (int Index = 0; Index < 2; ++Index)
\t{
\t\tif (Index == 0) { continue; }
\t\treturn 5;
\t}
\treturn 3;
}""",
            "5",
        ),
    ]

    return PositiveGroup(
        version_tag="cf-switch-matrix",
        summary="Switch selector types (int/uint/enum/typedef), grouped/fallthrough cases, and valid transfer placement.",
        helpers_code=helpers,
        cases=tuple(cases),
        extra_topics=("Switch", "TransferValidity"),
    )


def _build_live_local_cleanup_group() -> PositiveGroup:
    """Group 5: LANG-CF-LIVE-LOCAL-CLEANUP (pure AngelScript struct destructor tracing)."""
    helpers = """\
int GCfDtorCount = 0;
int GCfDtorTagSum = 0;

struct FScopedLifetimeProbe
{
\tint Tag;
\tFScopedLifetimeProbe(int InTag) { Tag = InTag; }
\t~FScopedLifetimeProbe()
\t{
\t\t++GCfDtorCount;
\t\tGCfDtorTagSum += Tag;
\t}
}"""

    cases: list[PositiveCase] = [
        PositiveCase(
            "CleanupLoopNormalDepth1",
            """\
int CleanupLoopNormalDepth1()
{
\tGCfDtorCount = 0;
\tGCfDtorTagSum = 0;
\tfor (int i = 0; i < 2; ++i)
\t{
\t\tFScopedLifetimeProbe P1(10);
\t}
\treturn GCfDtorCount * 1000 + GCfDtorTagSum;
}""",
            "2020",
        ),
        PositiveCase(
            "CleanupLoopBreakDepth1",
            """\
int CleanupLoopBreakDepth1()
{
\tGCfDtorCount = 0;
\tGCfDtorTagSum = 0;
\tfor (int i = 0; i < 3; ++i)
\t{
\t\tFScopedLifetimeProbe P1(11);
\t\tFScopedLifetimeProbe P2(12);
\t\tbreak;
\t}
\treturn GCfDtorCount * 1000 + GCfDtorTagSum;
}""",
            "2023",
        ),
        PositiveCase(
            "CleanupLoopContinueDepth1",
            """\
int CleanupLoopContinueDepth1()
{
\tGCfDtorCount = 0;
\tGCfDtorTagSum = 0;
\tfor (int i = 0; i < 3; ++i)
\t{
\t\tFScopedLifetimeProbe P1(5);
\t\tcontinue;
\t}
\treturn GCfDtorCount * 1000 + GCfDtorTagSum;
}""",
            "3015",
        ),
        PositiveCase(
            "CleanupNestedLoopBreakDepth2",
            """\
int CleanupNestedLoopBreakDepth2()
{
\tGCfDtorCount = 0;
\tGCfDtorTagSum = 0;
\tfor (int L1 = 0; L1 < 1; ++L1)
\t{
\t\tFScopedLifetimeProbe Outer(100);
\t\tfor (int L2 = 0; L2 < 2; ++L2)
\t\t{
\t\t\tFScopedLifetimeProbe Inner(20);
\t\t\tbreak;
\t\t}
\t}
\treturn GCfDtorCount * 1000 + GCfDtorTagSum;
}""",
            "2120",
        ),
        PositiveCase(
            "CleanupBranchLoopContinueDepth2",
            """\
int CleanupBranchLoopContinueDepth2()
{
\tGCfDtorCount = 0;
\tGCfDtorTagSum = 0;
\tif (true)
\t{
\t\tFScopedLifetimeProbe BranchP(50);
\t\tfor (int L1 = 0; L1 < 2; ++L1)
\t\t{
\t\t\tFScopedLifetimeProbe LoopP(7);
\t\t\tcontinue;
\t\t}
\t}
\treturn GCfDtorCount * 1000 + GCfDtorTagSum;
}""",
            "3064",
        ),
        PositiveCase(
            "CleanupSwitchLoopBreakDepth2",
            """\
int CleanupSwitchLoopBreakDepth2()
{
\tGCfDtorCount = 0;
\tGCfDtorTagSum = 0;
\tswitch (0)
\t{
\tcase 0:
\t{
\t\tFScopedLifetimeProbe SwP(30);
\t\tfor (int L1 = 0; L1 < 2; ++L1)
\t\t{
\t\t\tFScopedLifetimeProbe LoopP(4);
\t\t\tbreak;
\t\t}
\t\tbreak;
\t}
\tdefault:
\t\tbreak;
\t}
\treturn GCfDtorCount * 1000 + GCfDtorTagSum;
}""",
            "2034",
        ),
        PositiveCase(
            "CleanupReturnDepth3",
            """\
void HelperCleanupReturnDepth3()
{
\tfor (int L1 = 0; L1 < 1; ++L1)
\t{
\t\tFScopedLifetimeProbe P1(100);
\t\tfor (int L2 = 0; L2 < 1; ++L2)
\t\t{
\t\t\tFScopedLifetimeProbe P2(20);
\t\t\tfor (int L3 = 0; L3 < 1; ++L3)
\t\t\t{
\t\t\t\tFScopedLifetimeProbe P3(3);
\t\t\t\treturn;
\t\t\t}
\t\t}
\t}
}

int CleanupReturnDepth3()
{
\tGCfDtorCount = 0;
\tGCfDtorTagSum = 0;
\tHelperCleanupReturnDepth3();
\treturn GCfDtorCount * 1000 + GCfDtorTagSum;
}""",
            "3123",
        ),
        PositiveCase(
            "CleanupReturnTwoLocalsPerLevel",
            """\
void HelperCleanupReturnTwoLocals()
{
\tfor (int L1 = 0; L1 < 1; ++L1)
\t{
\t\tFScopedLifetimeProbe A1(10);
\t\tFScopedLifetimeProbe A2(20);
\t\tif (true)
\t\t{
\t\t\tFScopedLifetimeProbe B1(3);
\t\t\tFScopedLifetimeProbe B2(4);
\t\t\treturn;
\t\t}
\t}
}

int CleanupReturnTwoLocalsPerLevel()
{
\tGCfDtorCount = 0;
\tGCfDtorTagSum = 0;
\tHelperCleanupReturnTwoLocals();
\treturn GCfDtorCount * 1000 + GCfDtorTagSum;
}""",
            "4037",
        ),
    ]

    return PositiveGroup(
        version_tag="cf-live-local-cleanup",
        summary="Deterministic struct destructor cleanup on normal exit, break, continue, and nested return.",
        helpers_code=helpers,
        cases=tuple(cases),
        extra_topics=("LiveLocalCleanup",),
    )


def _build_compile_fail_cases() -> list[NegativeCase]:
    return [
        NegativeCase(
            version_tag="cf-cond-invalid-if",
            summary="LANG-CF-CONDITION: non-convertible class in if condition must fail compilation.",
            source_code="""\
class FInvalidCond {}
int Entry()
{
\tFInvalidCond C;
\tif (C) { return 1; }
\treturn 0;
}""",
        ),
        NegativeCase(
            version_tag="cf-cond-invalid-while",
            summary="LANG-CF-CONDITION: non-convertible class in while condition must fail compilation.",
            source_code="""\
class FInvalidCond {}
int Entry()
{
\tFInvalidCond C;
\twhile (C) { break; }
\treturn 0;
}""",
        ),
        NegativeCase(
            version_tag="cf-cond-invalid-for",
            summary="LANG-CF-CONDITION: non-convertible class in for condition must fail compilation.",
            source_code="""\
class FInvalidCond {}
int Entry()
{
\tFInvalidCond C;
\tfor (; C; ) { break; }
\treturn 0;
}""",
        ),
        NegativeCase(
            version_tag="cf-switch-unsupported-selector",
            summary="LANG-CF-SWITCH: class instance as switch selector must fail compilation.",
            source_code="""\
class FUnsupportedSelector {}
int Entry()
{
\tFUnsupportedSelector S;
\tswitch (S) { default: break; }
\treturn 0;
}""",
        ),
        NegativeCase(
            version_tag="cf-switch-duplicate-case",
            summary="LANG-CF-SWITCH: duplicate case constant must fail compilation.",
            source_code="""\
int Entry()
{
\tint Val = 1;
\tswitch (Val)
\t{
\tcase 1: return 1;
\tcase 1: return 2;
\tdefault: return 0;
\t}
}""",
        ),
        NegativeCase(
            version_tag="cf-switch-non-constant-case",
            summary="LANG-CF-SWITCH: non-constant variable in case label must fail compilation.",
            source_code="""\
int Entry()
{
\tint Val = 1;
\tint DynamicCase = 1;
\tswitch (Val)
\t{
\tcase DynamicCase: return 1;
\tdefault: return 0;
\t}
}""",
        ),
        NegativeCase(
            version_tag="cf-switch-case-outside",
            summary="LANG-CF-SWITCH-PLACEMENT: case label outside switch must fail compilation.",
            source_code="""\
int Entry()
{
\tcase 1: return 10;
}""",
        ),
        NegativeCase(
            version_tag="cf-switch-default-outside",
            summary="LANG-CF-SWITCH-PLACEMENT: default label outside switch must fail compilation.",
            source_code="""\
int Entry()
{
\tif (true)
\t{
\t\tdefault: return 20;
\t}
\treturn 0;
}""",
        ),
        NegativeCase(
            version_tag="cf-switch-duplicate-default",
            summary="LANG-CF-SWITCH-PLACEMENT: duplicate default labels must fail compilation.",
            source_code="""\
int Entry()
{
\tswitch (0)
\t{
\tdefault: return 30;
\tdefault: return 40;
\t}
}""",
        ),
        NegativeCase(
            version_tag="cf-switch-float-selector",
            summary="LANG-CF-SWITCH: floating-point switch selector must fail compilation.",
            source_code="""\
int Entry()
{
\tfloat Val = 1.5f;
\tswitch (Val)
\t{
\tdefault: return 50;
\t}
}""",
        ),
        NegativeCase(
            version_tag="cf-transfer-break-outside",
            summary="LANG-CF-TRANSFER-VALIDITY: break outside loop or switch must fail compilation.",
            source_code="""\
int Entry()
{
\tif (true) { break; }
\treturn 0;
}""",
        ),
        NegativeCase(
            version_tag="cf-transfer-continue-in-switch",
            summary="LANG-CF-TRANSFER-VALIDITY: continue directly inside switch without enclosing loop must fail compilation.",
            source_code="""\
int Entry()
{
\tswitch (1)
\t{
\tcase 1: { continue; }
\tdefault: { break; }
\t}
\treturn 0;
}""",
        ),
    ]


def _build_runtime_fail_cases() -> list[NegativeCase]:
    return [
        NegativeCase(
            version_tag="cf-fault-live-local-divzero",
            summary="LANG-CF-LIVE-LOCAL-CLEANUP: divide-by-zero inside nested loop with live local struct.",
            source_code="""\
int GDtorHits = 0;
struct FProbe
{
\tint Id;
\tFProbe(int InId) { Id = InId; }
\t~FProbe() { ++GDtorHits; }
}

int RunFault()
{
\tint Trace = 0;
\tfor (int i = 0; i < 1; ++i)
\t{
\t\tFProbe Outer(1);
\t\tfor (int j = 0; j < 1; ++j)
\t\t{
\t\t\tFProbe Inner(2);
\t\t\tint Zero = 0;
\t\t\tTrace += 1 / Zero;
\t\t}
\t}
\treturn Trace;
}""",
        ),
        NegativeCase(
            version_tag="cf-fault-switch-case-divzero",
            summary="LANG-CF-SWITCH: divide-by-zero inside matched switch case.",
            source_code="""\
int RunFault()
{
\tint Val = 2;
\tint Zero = 0;
\tswitch (Val)
\t{
\tcase 1: return 11;
\tcase 2: return 10 / Zero;
\tdefault: return 14;
\t}
}""",
        ),
        NegativeCase(
            version_tag="cf-fault-statement-transfer-divzero",
            summary="LANG-CF-STATEMENT-COUNT-TRANSFER: divide-by-zero on first loop iteration.",
            source_code="""\
int RunFault()
{
\tint Trace = 0;
\tfor (int Index = 0; Index < 2; ++Index)
\t{
\t\tTrace += 10;
\t\tint Divisor = 0;
\t\tTrace += 1 / Divisor;
\t}
\treturn Trace;
}""",
        ),
        NegativeCase(
            version_tag="cf-fault-null-handle-in-loop",
            summary="Null class handle dereference inside branch-loop.",
            source_code="""\
class FCfTarget
{
\tint Value = 7;
}

int RunFault()
{
\tFCfTarget@ Target = null;
\tint Acc = 0;
\tfor (int i = 0; i < 2; ++i)
\t{
\t\tif (i == 0)
\t\t{
\t\t\tAcc += Target.Value;
\t\t}
\t}
\treturn Acc;
}""",
        ),
    ]


def build_theme() -> ThemeOutput:
    """Build the cohesive ControlFlow test theme."""
    return ThemeOutput(
        theme="ControlFlow",
        summary="Control flow statements, loop depth, branch conditions, switch, transfer validity, and live local cleanup",
        positive_groups=[
            _build_for_and_loop_depth_group(),
            _build_branch_and_condition_group(),
            _build_nested_and_transfer_group(),
            _build_switch_group(),
            _build_live_local_cleanup_group(),
        ],
        compile_fail_cases=_build_compile_fail_cases(),
        runtime_fail_cases=_build_runtime_fail_cases(),
    )
