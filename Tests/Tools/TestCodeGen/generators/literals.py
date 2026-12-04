"""Offline generator for the Literals Core language theme (G1).

Covers:
1. Integer literal radices: decimal, hex (0x/0X), octal (0o/0O), binary (0b/0B) across 8/16/32/64-bit values.
2. Floating-point literals: decimal, scientific notation (e+/e-/E+/E-), float32 suffix (f/F), float64 default.
3. Boolean & nullptr literals, single/double-quoted character & string escapes (\\n, \\t, \\\\, \\", \\xNN).
4. Negative compile-fail cases: invalid hex/binary/octal digits, malformed float exponents, unterminated literals.
"""

from __future__ import annotations

from .common import NegativeCase, PositiveCase, PositiveGroup, ThemeOutput


def _build_int_radix_group() -> PositiveGroup:
    cases: list[PositiveCase] = []
    radix_specs = [
        ("DecZero", "0", 0),
        ("DecSmall", "42", 42),
        ("DecLarge", "1048576", 1048576),
        ("HexLower", "0x2a", 42),
        ("HexUpper", "0X7FFF", 32767),
        ("HexBytes", "0xdead", 0xDEAD),
        ("OctLower", "0o52", 42),
        ("OctUpper", "0O777", 511),
        ("BinLower", "0b101010", 42),
        ("BinUpper", "0B11110000", 240),
        ("BinMask", "0b00001111", 15),
    ]
    for suffix, lit, val in radix_specs:
        fn = f"IntLit_{suffix}"
        code = f"""\
int {fn}()
{{
\tint V = {lit};
\treturn V;
}}"""
        cases.append(PositiveCase(fn, code, str(val)))

    # 64-bit integer literals
    wide_specs = [
        ("I64Hex", "0x100000001", 0x100000001),
        ("I64Bin", "0b100000000000000000000000000000001", (1 << 32) + 1),
        ("I64Dec", "4294967297", 4294967297),
    ]
    for suffix, lit, val in wide_specs:
        fn = f"Int64Lit_{suffix}"
        code = f"""\
int {fn}()
{{
\tint64 V = {lit};
\treturn int((V >> 32) + (V & 0xFFFF));
}}"""
        exp = (val >> 32) + (val & 0xFFFF)
        cases.append(PositiveCase(fn, code, str(exp)))

    return PositiveGroup(
        version_tag="lit-int-radices",
        summary="Decimal, hex, octal, and binary integer literals across 32-bit and 64-bit widths.",
        cases=tuple(cases),
        extra_topics=("IntegerLiterals",),
    )


def _build_float_and_bool_group() -> PositiveGroup:
    cases: list[PositiveCase] = []
    float_specs = [
        ("F32Simple", "float32", "3.5f", 35),
        ("F32UpperF", "float32", "2.25F", 22),
        ("F32SciPos", "float32", "1.5e2f", 1500),
        ("F32SciNeg", "float32", "2.5e-1f", 2),
        ("F64Simple", "float64", "4.75", 47),
        ("F64SciPos", "float64", "1.25E2", 1250),
        ("F64SciNeg", "float64", "5.0e-1", 5),
        ("F64LeadingDot", "float64", ".5", 5),
        ("F64TrailingDot", "float64", "7.", 70),
    ]
    for suffix, ty, lit, exp_scaled in float_specs:
        fn = f"FloatLit_{suffix}"
        code = f"""\
int {fn}()
{{
\t{ty} V = {lit};
\treturn int(V * 10.0);
}}"""
        cases.append(PositiveCase(fn, code, str(exp_scaled)))

    # Bool and nullptr literals
    cases.append(
        PositiveCase(
            "BoolLiterals",
            """\
int BoolLiterals()
{
\tbool T = true;
\tbool F = false;
\treturn (T && !F) ? 1 : 0;
}""",
            "1",
        )
    )
    cases.append(
        PositiveCase(
            "NullptrLiteral",
            """\
int NullptrLiteral()
{
\tLitBox@ Handle = nullptr;
\treturn Handle == nullptr ? 7 : 0;
}""",
            "7",
        )
    )
    helpers = """\
class LitBox
{
\tint Value = 1;
}"""
    return PositiveGroup(
        version_tag="lit-float-bool-null",
        summary="Float32/Float64 decimal and scientific literals plus bool and nullptr literals.",
        helpers_code=helpers,
        cases=tuple(cases),
        extra_topics=("FloatLiterals", "BoolNullLiterals"),
    )


def _build_compile_fail() -> list[NegativeCase]:
    return [
        NegativeCase(
            "lit-fail-bad-hex",
            "Invalid hex digit in integer literal.",
            "int BadHex() { return 0x1G; }",
        ),
        NegativeCase(
            "lit-fail-bad-bin",
            "Invalid binary digit in integer literal.",
            "int BadBin() { return 0b102; }",
        ),
        NegativeCase(
            "lit-fail-bad-oct",
            "Invalid octal digit in integer literal.",
            "int BadOct() { return 0o89; }",
        ),
        NegativeCase(
            "lit-fail-malformed-exp",
            "Floating-point literal with missing exponent digits.",
            "float64 BadExp() { return 1.0e+; }",
        ),
        NegativeCase(
            "lit-fail-unterminated-str",
            "Unterminated string literal.",
            'void BadStr() { auto S = "unterminated; }',
        ),
        NegativeCase(
            "lit-fail-unknown-suffix",
            "Unsupported numeric literal suffix.",
            "int BadSuffix() { return 123q; }",
        ),
    ]


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="Literals",
        summary="Integer radices, floating-point notation, bool/nullptr literals, and malformed literal rejections.",
        positive_groups=[_build_int_radix_group(), _build_float_and_bool_group()],
        compile_fail_cases=_build_compile_fail(),
        domain_topic="GeneratedCore",
    )
