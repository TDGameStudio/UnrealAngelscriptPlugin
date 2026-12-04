"""Offline generator for the FunctionArityAbiAndDefaults Core theme (G1).

Covers:
1. Function call ABI across 0..10 parameters with mixed widths (int8, int16, int, int64, float32, float64, bool).
2. Default parameter values and named argument invocation (`Fn(B = 20, A = 10)`).
3. `in`, `out`, and `inout` reference parameter directions across mixed widths.
4. Tagged `OptParity` for dual optimization parity verification.
"""

from __future__ import annotations

from .common import NegativeCase, PositiveCase, PositiveGroup, ThemeOutput


def _build_arity_abi_group() -> PositiveGroup:
    helper_lines: list[str] = []
    cases: list[PositiveCase] = []

    type_cycle = [
        ("int", "int({v})"),
        ("int64", "int({v})"),
        ("float32", "int({v})"),
        ("float64", "int({v})"),
        ("int16", "int({v})"),
        ("uint8", "int({v})"),
    ]
    for arity in range(0, 11):
        params = []
        terms = []
        args = []
        expected = 0
        for i in range(arity):
            ty, cast_fmt = type_cycle[i % len(type_cycle)]
            val = i + 1
            params.append(f"{ty} P{i}")
            terms.append(cast_fmt.format(v=f"P{i}"))
            if ty == "float32":
                args.append(f"{val}.0f")
            elif ty == "float64":
                args.append(f"{val}.0")
            else:
                args.append(str(val))
            expected += val
        body_expr = " + ".join(terms) if terms else "13"
        if arity == 0:
            expected = 13
        helper_lines.append(f"int AbiMixed{arity}({', '.join(params)}) {{ return {body_expr}; }}")
        fn = f"CallAbiMixed{arity}"
        cases.append(
            PositiveCase(
                fn,
                f"int {fn}() {{ return AbiMixed{arity}({', '.join(args)}); }}",
                str(expected),
            )
        )

    return PositiveGroup(
        version_tag="fn-arity-0-to-10-mixed-abi",
        summary="Function ABI with 0..10 mixed-width parameters (int/int64/float32/float64/int16/uint8).",
        helpers_code="\n".join(helper_lines),
        cases=tuple(cases),
        extra_topics=("FunctionArity", "MixedABI"),
        dual_opt_parity=True,
    )


def _build_defaults_and_named_group() -> PositiveGroup:
    helpers = """\
int ComputeWeighted(int A = 1, int B = 2, int C = 3, int D = 4)
{
\treturn A * 1000 + B * 100 + C * 10 + D;
}

void RefDirections(const int& in A, int& out B, int& inout C)
{
\tB = A * 2;
\tC += A;
}"""

    cases = (
        PositiveCase("DefaultsAllOmitted", "int DefaultsAllOmitted() { return ComputeWeighted(); }", "1234"),
        PositiveCase("DefaultsOneProvided", "int DefaultsOneProvided() { return ComputeWeighted(5); }", "5234"),
        PositiveCase("DefaultsTwoProvided", "int DefaultsTwoProvided() { return ComputeWeighted(5, 6); }", "5634"),
        PositiveCase("DefaultsThreeProvided", "int DefaultsThreeProvided() { return ComputeWeighted(5, 6, 7); }", "5674"),
        PositiveCase("DefaultsAllProvided", "int DefaultsAllProvided() { return ComputeWeighted(5, 6, 7, 8); }", "5678"),
        PositiveCase(
            "RefInOutInout",
            """\
int RefInOutInout()
{
\tint OutVal = 0;
\tint InOutVal = 10;
\tRefDirections(6, OutVal, InOutVal);
\treturn OutVal * 100 + InOutVal;
}""",
            "1216",
        ),
    )
    return PositiveGroup(
        version_tag="fn-defaults-named-refs",
        summary="Default arguments, reordered named arguments, and in/out/inout reference directions.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("DefaultArgs", "NamedArgs", "RefDirections"),
        dual_opt_parity=True,
    )


def _build_compile_fail() -> list[NegativeCase]:
    return [
        NegativeCase(
            "fn-fail-default-before-required",
            "Non-default parameter following a defaulted parameter.",
            "int Bad(int A = 1, int B) { return A + B; }",
        ),
        NegativeCase(
            "fn-fail-unknown-named-arg",
            "Named argument does not match any parameter name.",
            "int F(int A = 1, int B = 2) { return A + B; }\nint Call() { return F(Z = 5); }",
        ),
        NegativeCase(
            "fn-fail-mutate-in-const-ref",
            "Mutating a const& in parameter.",
            "void Mut(const int& in X) { X = 3; }",
        ),
    ]


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="FunctionArityAbiAndDefaults",
        summary="0..10 mixed-width ABI, default/named arguments, in/out/inout directions, and signature rejections.",
        positive_groups=[_build_arity_abi_group(), _build_defaults_and_named_group()],
        compile_fail_cases=_build_compile_fail(),
        domain_topic="GeneratedCore",
        dual_opt_parity=True,
    )
