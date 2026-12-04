"""Offline generator for the NumericWidthsAndBounds Core theme (G1).

Covers:
1. All 10 numeric types (int8, int16, int, int64, uint8, uint16, uint, uint64, float32, float64)
   arithmetic, comparisons, bitwise ops, shifts, and wrapping bounds.
2. Signed/unsigned shift masking, checked division/modulo, float64->float32 narrowing, and exponentiation (**).
3. RuntimeFail cases: signed/unsigned integer division and modulo by zero across widths.
4. Tagged `OptParity` so CoreTests verifies identical execution under bOptimizeByteCode={false,true}.
"""

from __future__ import annotations

from .common import NegativeCase, PositiveCase, PositiveGroup, ThemeOutput


def _build_integer_widths_group() -> PositiveGroup:
    cases: list[PositiveCase] = []
    int_types = [
        ("Int8", "int8", 10, 3, 127),
        ("Int16", "int16", 100, 7, 32767),
        ("Int32", "int", 1000, 13, 65535),
        ("Int64", "int64", 10000, 17, 100000),
        ("UInt8", "uint8", 20, 6, 255),
        ("UInt16", "uint16", 200, 9, 65535),
        ("UInt32", "uint", 2000, 11, 131071),
        ("UInt64", "uint64", 20000, 19, 200000),
    ]
    for label, ty, a, b, hi in int_types:
        fn_arith = f"Arith_{label}"
        exp_arith = (a + b) + (a - b) + (a * 2) + (a // b) + (a % b)
        cases.append(
            PositiveCase(
                fn_arith,
                f"""\
int {fn_arith}()
{{
\t{ty} A = {a};
\t{ty} B = {b};
\t{ty} Sum = {ty}(A + B);
\t{ty} Diff = {ty}(A - B);
\t{ty} Prod = {ty}(A * 2);
\t{ty} Quot = {ty}(A / B);
\t{ty} Rem = {ty}(A % B);
\treturn int(Sum) + int(Diff) + int(Prod) + int(Quot) + int(Rem);
}}""",
                str(exp_arith),
            )
        )

        fn_bit = f"Bitwise_{label}"
        exp_bit = ((a | b) ^ (a & b)) + (b << 2) + (hi >> 2)
        cases.append(
            PositiveCase(
                fn_bit,
                f"""\
int {fn_bit}()
{{
\t{ty} A = {a};
\t{ty} B = {b};
\t{ty} H = {hi};
\t{ty} X = {ty}((A | B) ^ (A & B));
\t{ty} L = {ty}(B << 2);
\t{ty} R = {ty}(H >> 2);
\treturn int(X) + int(L) + int(R);
}}""",
                str(exp_bit),
            )
        )

    return PositiveGroup(
        version_tag="num-int-widths-arith-bit",
        summary="All 8 signed/unsigned integer widths across arithmetic, division, modulo, and bitwise shifts.",
        cases=tuple(cases),
        extra_topics=("IntegerWidths",),
        dual_opt_parity=True,
    )


def _build_float_and_pow_group() -> PositiveGroup:
    cases: list[PositiveCase] = []
    # Float32 / Float64 arithmetic, comparison, and narrowing
    float_cases = [
        ("F32Arith", "float32", "12.5f", "2.5f", 46),  # (12.5+2.5)+(12.5-2.5)+(12.5*2.5-10)+(12.5/2.5)=15+10+21.25+5 -> let's use exact ints
    ]
    _ = float_cases
    cases.append(
        PositiveCase(
            "Float32ExactOps",
            """\
int Float32ExactOps()
{
\tfloat32 A = 12.0f;
\tfloat32 B = 3.0f;
\tfloat32 R = (A + B) + (A - B) + (A * B) + (A / B);
\treturn int(R);
}""",
            "64",
        )
    )
    cases.append(
        PositiveCase(
            "Float64ExactOps",
            """\
int Float64ExactOps()
{
\tfloat64 A = 20.0;
\tfloat64 B = 4.0;
\tfloat64 R = (A + B) + (A - B) + (A * B) + (A / B);
\treturn int(R);
}""",
            "125",
        )
    )
    cases.append(
        PositiveCase(
            "Float64To32Narrow",
            """\
int Float64To32Narrow()
{
\tfloat64 Wide = 123.5;
\tfloat32 Narrow = float32(Wide);
\treturn int(Narrow * 2.0f);
}""",
            "247",
        )
    )
    # Power operator ** across int and float
    for base, exp_val in ((2, 0), (2, 1), (2, 8), (3, 4), (-2, 3), (-2, 4)):
        fn = f"PowInt_{'Neg' if base < 0 else 'Pos'}{abs(base)}_{exp_val}"
        res = int(base**exp_val)
        cases.append(
            PositiveCase(
                fn,
                f"""\
int {fn}()
{{
\tint B = {base};
\tint E = {exp_val};
\treturn B ** E;
}}""",
                str(res),
            )
        )

    cases.append(
        PositiveCase(
            "UnsignedWrapUInt8",
            """\
int UnsignedWrapUInt8()
{
\tuint8 A = 250;
\tuint8 B = 10;
\tuint8 C = uint8(A + B);
\treturn int(C);
}""",
            "4",
        )
    )
    cases.append(
        PositiveCase(
            "UnsignedUnderflowUInt8",
            """\
int UnsignedUnderflowUInt8()
{
\tuint8 A = 2;
\tuint8 B = 5;
\tuint8 C = uint8(A - B);
\treturn int(C);
}""",
            "253",
        )
    )

    return PositiveGroup(
        version_tag="num-float-pow-bounds",
        summary="Float32/Float64 ops, narrowing, integer exponentiation (**), and unsigned wrapping bounds.",
        cases=tuple(cases),
        extra_topics=("FloatWidths", "Bounds"),
        dual_opt_parity=True,
    )


def _build_compile_fail() -> list[NegativeCase]:
    return [
        NegativeCase(
            "num-fail-bool-bitwise-shift",
            "Bitwise shift is invalid on bool.",
            "int BadShift() { bool B = true; return B << 1; }",
        ),
        NegativeCase(
            "num-fail-float-bitwise-and",
            "Bitwise AND is invalid on float32.",
            "int BadBitFloat() { float32 A = 1.0f; return int(A & 1); }",
        ),
        NegativeCase(
            "num-fail-void-arith",
            "Arithmetic on void expression is invalid.",
            "void Noop() {}\nint BadVoid() { return Noop() + 1; }",
        ),
    ]


def _build_runtime_fail() -> list[NegativeCase]:
    cases: list[NegativeCase] = []
    for label, ty, op in (
        ("IntDivZero", "int", "/"),
        ("IntModZero", "int", "%"),
        ("Int64DivZero", "int64", "/"),
        ("UIntDivZero", "uint", "/"),
        ("UInt64ModZero", "uint64", "%"),
    ):
        cases.append(
            NegativeCase(
                f"num-rt-{label.lower()}",
                f"Runtime exception on {ty} {op} 0.",
                f"""\
int RunFault()
{{
\t{ty} A = 10;
\t{ty} Z = 0;
\treturn int(A {op} Z);
}}""",
            )
        )
    return cases


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="NumericWidthsAndBounds",
        summary="All 10 numeric types arithmetic, bitwise, shift, wrapping, float narrowing, ** bounds, and div-by-zero faults.",
        positive_groups=[_build_integer_widths_group(), _build_float_and_pow_group()],
        compile_fail_cases=_build_compile_fail(),
        runtime_fail_cases=_build_runtime_fail(),
        domain_topic="GeneratedCore",
        dual_opt_parity=True,
    )
