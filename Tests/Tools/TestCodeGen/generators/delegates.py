"""Offline generator for the Delegates Unreal AngelScript theme (G1).

Covers:
1. Unreal `DECLARE_DELEGATE_RetVal*` across arities 0..9 (binding & executing).
2. Rebinding delegate handles, passing delegates as parameters, storing in class fields, and IsBound checks.
3. CompileFail: signature mismatch, removed delegate/event keyword syntax, invalid callable forms.
4. RuntimeFail: invoking an unbound delegate via Execute().
"""

from __future__ import annotations

from .common import NegativeCase, PositiveCase, PositiveGroup, ThemeOutput

_ARITY_SUFFIXES = (
    "",
    "_OneParam",
    "_TwoParams",
    "_ThreeParams",
    "_FourParams",
    "_FiveParams",
    "_SixParams",
    "_SevenParams",
    "_EightParams",
    "_NineParams",
)


def _build_arity_group() -> PositiveGroup:
    helper_lines: list[str] = []
    cases: list[PositiveCase] = []

    for arity in range(0, 10):
        suffix = _ARITY_SUFFIXES[arity]
        params_decl = ", ".join(f"int P{i}" for i in range(arity))
        param_types = ", ".join("int" for _ in range(arity))
        params_sum = " + ".join(f"P{i}" for i in range(arity)) if arity > 0 else "7"
        args_vals = ", ".join(str(i + 1) for i in range(arity))
        expected = sum(range(1, arity + 1)) if arity > 0 else 7

        if arity == 0:
            helper_lines.append(f"DECLARE_DELEGATE_RetVal(int, FArity{arity});")
        else:
            helper_lines.append(f"DECLARE_DELEGATE_RetVal{suffix}(int, FArity{arity}, {param_types});")
        helper_lines.append(
            f"int ImplArity{arity}({params_decl}) {{ return {params_sum}; }}"
        )

        fn = f"CallDelegateArity{arity}"
        code = f"""\
int {fn}()
{{
\tFArity{arity} Cb;
\tCb.Bind(ImplArity{arity});
\treturn Cb.Execute({args_vals});
}}"""
        cases.append(PositiveCase(fn, code, str(expected)))

    return PositiveGroup(
        version_tag="delegates-arity-0-to-9",
        summary="Unreal DECLARE_DELEGATE_RetVal binding and execution across 0..9 integer parameters.",
        helpers_code="\n".join(helper_lines),
        cases=tuple(cases),
        extra_topics=("DelegateArity",),
    )


def _build_higher_order_group() -> PositiveGroup:
    helpers = """\
DECLARE_DELEGATE_RetVal_OneParam(int, FUnaryOp, int);
DECLARE_DYNAMIC_DELEGATE_RetVal_OneParam(int, FDynamicUnaryOp, int, X);
int DoubleVal(int X) { return X * 2; }
int TripleVal(int X) { return X * 3; }

int ApplyTwice(const FUnaryOp& Op, int Seed)
{
\treturn Op.Execute(Op.Execute(Seed));
}

UCLASS()
class UCallbackHolder : UObject
{
\tUPROPERTY()
\tFDynamicUnaryOp Stored;

\tUFUNCTION()
\tint TripleMethod(int X) const { return X * 3; }

\tint Run(int V) { return Stored.IsBound() ? Stored.Execute(V) : -1; }
}"""

    cases = (
        PositiveCase(
            "DelegatePassAsParam",
            """\
int DelegatePassAsParam()
{
\tFUnaryOp Op;
\tOp.Bind(DoubleVal);
\treturn ApplyTwice(Op, 5);
}""",
            "20",
        ),
        PositiveCase(
            "DelegateRebind",
            """\
int DelegateRebind()
{
\tFUnaryOp Op;
\tOp.Bind(DoubleVal);
\tint A = Op.Execute(4);
\tOp.Bind(TripleVal);
\tint B = Op.Execute(4);
\treturn A + B;
}""",
            "20",
        ),
        PositiveCase(
            "DelegateInClassField",
            """\
int DelegateInClassField()
{
\tUCallbackHolder H = Cast<UCallbackHolder>(NewObject(nullptr, UCallbackHolder::StaticClass()));
\tint Before = H.Run(3);
\tH.Stored.BindUFunction(H, FName("TripleMethod"));
\tint After = H.Run(3);
\treturn Before + After;
}""",
            "8",
        ),
    )
    return PositiveGroup(
        version_tag="delegates-higher-order-and-fields",
        summary="Unreal delegates passed as parameters, rebound dynamically, and stored in class fields.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("HigherOrder",),
    )


def _build_compile_fail() -> list[NegativeCase]:
    return [
        NegativeCase(
            "del-fail-sig-mismatch",
            "Binding function with mismatched parameter count to delegate.",
            """\
DECLARE_DELEGATE_RetVal_OneParam(int, FOne, int);
int TwoArgs(int A, int B) { return A + B; }
void BadBind() { FOne Cb; Cb.Bind(TwoArgs); }""",
        ),
        NegativeCase(
            "del-fail-return-mismatch",
            "Binding void function to int-returning delegate.",
            """\
DECLARE_DELEGATE_RetVal_OneParam(int, FRetInt, int);
void RetVoid(int A) {}
void BadRet() { FRetInt Cb; Cb.Bind(RetVoid); }""",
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
            "Executing an unbound delegate throws a runtime exception.",
            """\
DECLARE_DELEGATE_RetVal_OneParam(int, FNullOp, int);
int RunFault()
{
\tFNullOp Cb;
\treturn Cb.Execute(5);
}""",
        ),
    ]


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="Delegates",
        summary="Unreal delegates across 0..9 arities, higher-order rebinding, signature rejections, and unbound-execute faults.",
        positive_groups=[_build_arity_group(), _build_higher_order_group()],
        compile_fail_cases=_build_compile_fail(),
        runtime_fail_cases=_build_runtime_fail(),
        domain_topic="GeneratedUE",
    )
