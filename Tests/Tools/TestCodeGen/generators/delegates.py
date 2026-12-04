"""Offline generator for the Delegates / Funcdef Core language theme (G1).

Covers:
1. Funcdef / callable handles across arities 0..9 (void & int return, value & ref params).
2. Rebinding funcdef handles, passing funcdefs as parameters, storing in class fields, and null checks.
3. CompileFail: signature mismatch, removed delegate/event keyword syntax, invalid callable forms.
4. RuntimeFail: invoking a null funcdef handle.
"""

from __future__ import annotations

from .common import NegativeCase, PositiveCase, PositiveGroup, ThemeOutput


def _build_arity_group() -> PositiveGroup:
    helper_lines: list[str] = []
    cases: list[PositiveCase] = []

    for arity in range(0, 10):
        params_decl = ", ".join(f"int P{i}" for i in range(arity))
        params_sum = " + ".join(f"P{i}" for i in range(arity)) if arity > 0 else "7"
        args_vals = ", ".join(str(i + 1) for i in range(arity))
        expected = sum(range(1, arity + 1)) if arity > 0 else 7

        helper_lines.append(f"funcdef int FArity{arity}({params_decl});")
        helper_lines.append(
            f"int ImplArity{arity}({params_decl}) {{ return {params_sum}; }}"
        )

        fn = f"CallFuncdefArity{arity}"
        code = f"""\
int {fn}()
{{
\tFArity{arity}@ Cb = ImplArity{arity};
\treturn Cb({args_vals});
}}"""
        cases.append(PositiveCase(fn, code, str(expected)))

    return PositiveGroup(
        version_tag="delegates-arity-0-to-9",
        summary="Funcdef handle binding and invocation across 0..9 integer parameters.",
        helpers_code="\n".join(helper_lines),
        cases=tuple(cases),
        extra_topics=("FuncdefArity",),
    )


def _build_higher_order_group() -> PositiveGroup:
    helpers = """\
funcdef int FUnaryOp(int X);
int DoubleVal(int X) { return X * 2; }
int TripleVal(int X) { return X * 3; }

int ApplyTwice(FUnaryOp@ Op, int Seed)
{
\treturn Op(Op(Seed));
}

class CallbackHolder
{
\tFUnaryOp@ Stored = nullptr;
\tint Run(int V) { return Stored !is nullptr ? Stored(V) : -1; }
}"""

    cases = (
        PositiveCase(
            "FuncdefPassAsParam",
            """\
int FuncdefPassAsParam()
{
\treturn ApplyTwice(DoubleVal, 5);
}""",
            "20",
        ),
        PositiveCase(
            "FuncdefRebind",
            """\
int FuncdefRebind()
{
\tFUnaryOp@ Op = DoubleVal;
\tint A = Op(4);
\t@Op = TripleVal;
\tint B = Op(4);
\treturn A + B;
}""",
            "20",
        ),
        PositiveCase(
            "FuncdefInClassField",
            """\
int FuncdefInClassField()
{
\tCallbackHolder H;
\tint Before = H.Run(3);
\t@H.Stored = TripleVal;
\tint After = H.Run(3);
\treturn Before + After;
}""",
            "8",
        ),
    )
    return PositiveGroup(
        version_tag="delegates-higher-order-and-fields",
        summary="Funcdef handles passed as parameters, rebound dynamically, and stored in class fields.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("HigherOrder",),
    )


def _build_compile_fail() -> list[NegativeCase]:
    return [
        NegativeCase(
            "del-fail-sig-mismatch",
            "Assigning function with mismatched parameter count to funcdef.",
            """\
funcdef int FOne(int A);
int TwoArgs(int A, int B) { return A + B; }
void BadBind() { FOne@ Cb = TwoArgs; }""",
        ),
        NegativeCase(
            "del-fail-return-mismatch",
            "Assigning void function to int-returning funcdef.",
            """\
funcdef int FRetInt(int A);
void RetVoid(int A) {}
void BadRet() { FRetInt@ Cb = RetVoid; }""",
        ),
        NegativeCase(
            "del-fail-removed-delegate-kw",
            "Removed bare delegate keyword syntax (AS3244).",
            "delegate void OldDelegate();",
        ),
        NegativeCase(
            "del-fail-removed-event-kw",
            "Removed bare event keyword syntax (AS3244).",
            "event void OldEvent();",
        ),
    ]


def _build_runtime_fail() -> list[NegativeCase]:
    return [
        NegativeCase(
            "del-rt-null-invoke",
            "Invoking a null funcdef handle throws a runtime exception.",
            """\
funcdef int FNullOp(int X);
int RunFault()
{
\tFNullOp@ Cb = nullptr;
\treturn Cb(5);
}""",
        ),
    ]


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="Delegates",
        summary="Funcdef handles across 0..9 arities, higher-order rebinding, signature rejections, and null-invoke faults.",
        positive_groups=[_build_arity_group(), _build_higher_order_group()],
        compile_fail_cases=_build_compile_fail(),
        runtime_fail_cases=_build_runtime_fail(),
        domain_topic="GeneratedUE",
    )
