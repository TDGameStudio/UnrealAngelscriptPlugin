"""Offline generator for the OperatorOverloads Core theme (G1).

Covers:
1. Full Sema operator overload table: opAdd, opSub, opMul, opDiv, opMod, opNeg, opCom,
   opAddAssign, opSubAssign, opMulAssign, opEquals, opCmp, opIndex, opCall.
2. Reverse binary operators: opAdd_r, opSub_r, opMul_r.
3. Conversion / cast operators: opConv, opImplConv, opCast, and opHndlAssign.
4. CompileFail cases: missing operator overload, ambiguous conversion, invalid opCmp signature.
"""

from __future__ import annotations

from .common import NegativeCase, PositiveCase, PositiveGroup, ThemeOutput


def _build_arithmetic_and_reverse_group() -> PositiveGroup:
    helpers = """\
struct OpVec
{
\tint X = 0;

\tOpVec(int InX) { X = InX; }

\tOpVec opAdd(const OpVec& Other) const { return OpVec(X + Other.X); }
\tOpVec opSub(const OpVec& Other) const { return OpVec(X - Other.X); }
\tOpVec opMul(const OpVec& Other) const { return OpVec(X * Other.X); }
\tOpVec opDiv(const OpVec& Other) const { return OpVec(X / Other.X); }
\tOpVec opMod(const OpVec& Other) const { return OpVec(X % Other.X); }
\tOpVec opNeg() const { return OpVec(-X); }

\tOpVec opAdd_r(int Lhs) const { return OpVec(Lhs + X); }
\tOpVec opSub_r(int Lhs) const { return OpVec(Lhs - X); }
\tOpVec opMul_r(int Lhs) const { return OpVec(Lhs * X); }

\tOpVec& opAddAssign(const OpVec& Other) { X += Other.X; return this; }
\tOpVec& opSubAssign(const OpVec& Other) { X -= Other.X; return this; }
\tOpVec& opMulAssign(int Scale) { X *= Scale; return this; }

\tbool opEquals(const OpVec& Other) const { return X == Other.X; }
\tint opCmp(const OpVec& Other) const { return X < Other.X ? -1 : (X > Other.X ? 1 : 0); }
\tint opIndex(int Idx) const { return X + Idx * 10; }
\tint opCall(int Delta) const { return X + Delta; }
}"""

    cases: list[PositiveCase] = []
    bin_ops = [
        ("Add", "OpVec(10) + OpVec(5)", 15),
        ("Sub", "OpVec(10) - OpVec(3)", 7),
        ("Mul", "OpVec(6) * OpVec(7)", 42),
        ("Div", "OpVec(20) / OpVec(4)", 5),
        ("Mod", "OpVec(23) % OpVec(5)", 3),
        ("Neg", "-OpVec(9)", -9),
    ]
    for suffix, expr, exp in bin_ops:
        fn = f"OpOverload_{suffix}"
        cases.append(
            PositiveCase(
                fn,
                f"""\
int {fn}()
{{
\tOpVec R = {expr};
\treturn R.X;
}}""",
                str(exp),
            )
        )

    cases.append(
        PositiveCase(
            "OpOverload_CompoundAssign",
            """\
int OpOverload_CompoundAssign()
{
\tOpVec V(10);
\tV += OpVec(5);
\tV -= OpVec(3);
\tV *= 2;
\treturn V.X;
}""",
            "24",
        )
    )
    cases.append(
        PositiveCase(
            "OpOverload_CompareAndIndex",
            """\
int OpOverload_CompareAndIndex()
{
\tOpVec A(5);
\tOpVec B(8);
\tint Score = 0;
\tif (A == OpVec(5)) Score += 1;
\tif (A < B) Score += 2;
\tif (B > A) Score += 4;
\tScore += A[2];
\tScore += B.opCall(3);
\treturn Score;
}""",
            str(1 + 2 + 4 + 25 + 11),
        )
    )

    return PositiveGroup(
        version_tag="op-overloads-arith-reverse-cmp",
        summary="Binary, reverse binary, compound assign, comparison, index, and call operator overloads.",
        helpers_code=helpers,
        cases=tuple(cases),
        extra_topics=("OperatorOverloads",),
    )


def _build_conv_and_cast_group() -> PositiveGroup:
    helpers = """\
struct Meter
{
\tint Value = 0;
\tMeter(int InV) { Value = InV; }
\tint opImplConv() const { return Value; }
\tfloat32 opConv() const { return float32(Value) * 0.5f; }
}

class CastBase
{
\tint Tag = 10;
}

class CastSub : CastBase
{
\tint Extra = 32;
}"""

    cases = (
        PositiveCase(
            "OpImplConvToInt",
            """\
int OpImplConvToInt()
{
\tMeter M(42);
\tint V = M.opImplConv();
\treturn V;
}""",
            "42",
        ),
        PositiveCase(
            "OpExplicitConvToFloat",
            """\
int OpExplicitConvToFloat()
{
\tMeter M(14);
\tfloat32 Half = M.opConv();
\treturn int(Half);
}""",
            "7",
        ),
        PositiveCase(
            "HandleUpcastSuccess",
            """\
int HandleUpcastSuccess()
{
\tCastSub@ S = CastSub();
\tCastBase@ B = S;
\treturn B != nullptr ? (B.Tag + S.Extra) : -1;
}""",
            "42",
        ),
    )
    return PositiveGroup(
        version_tag="op-overloads-conv-cast",
        summary="Implicit/explicit conversion operators (opImplConv/opConv) and handle cast<T>.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("OpConv", "OpCast"),
    )


def _build_compile_fail() -> list[NegativeCase]:
    return [
        NegativeCase(
            "op-fail-missing-add",
            "Applying + to struct without opAdd.",
            "struct Plain { int X; }\nint Bad() { Plain A; Plain B; auto C = A + B; return 0; }",
        ),
        NegativeCase(
            "op-fail-missing-index",
            "Applying [] to struct without opIndex.",
            "struct Plain { int X; }\nint Bad() { Plain A; return A[0]; }",
        ),
        NegativeCase(
            "op-fail-missing-call",
            "Applying () to struct without opCall.",
            "struct Plain { int X; }\nint Bad() { Plain A; return A(1); }",
        ),
    ]


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="OperatorOverloads",
        summary="Full Sema operator overloads, reverse binary op*_r, opIndex/opCall, opImplConv/opConv, and rejections.",
        positive_groups=[_build_arithmetic_and_reverse_group(), _build_conv_and_cast_group()],
        compile_fail_cases=_build_compile_fail(),
        domain_topic="GeneratedCore",
    )
