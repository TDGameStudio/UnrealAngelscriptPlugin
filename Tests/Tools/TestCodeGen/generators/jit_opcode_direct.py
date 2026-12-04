"""Offline generator for JITOpcodeDirect (G7, GeneratedCore, OptParity).

Targets direct VM/JIT bytecode opcodes across integer, unsigned, 64-bit, float32, float64,
bitwise, shift, negation, comparison, conditional jump, indirect call, and handle ops so
3-way VM/BytecodeJIT/TypedASTJIT parity covers maximal opcode breadth.
"""

from __future__ import annotations

from .common import PositiveCase, PositiveGroup, ThemeOutput


def _build_direct_opcodes_group() -> PositiveGroup:
    cases = (
        PositiveCase(
            "JitOpInt32All",
            """\
int JitOpInt32All()
{
\tint A = 35;
\tint B = 6;
\tint R = (A + B) + (A - B) + (A * B) + (A / B) + (A % B) + (-B) + (~0);
\treturn R;
}""",
            str((35 + 6) + (35 - 6) + (35 * 6) + (35 // 6) + (35 % 6) + (-6) + (-1)),
        ),
        PositiveCase(
            "JitOpInt64AndUInt64All",
            """\
int JitOpInt64AndUInt64All()
{
\tint64 A = 100;
\tint64 B = 7;
\tuint64 U = 200;
\tuint64 V = 9;
\tint64 S = (A + B) + (A - B) + (A * 2) + (A / B) + (A % B) + (A << 1) + (A >> 2);
\tuint64 T = (U / V) + (U % V) + (U >> 3);
\treturn int(S + int64(T));
}""",
            str((107 + 93 + 200 + 14 + 2 + 200 + 25) + (22 + 2 + 25)),
        ),
        PositiveCase(
            "JitOpFloat32And64All",
            """\
int JitOpFloat32And64All()
{
\tfloat32 F1 = 9.0f;
\tfloat32 F2 = 3.0f;
\tfloat64 D1 = 16.0;
\tfloat64 D2 = 4.0;
\tfloat32 FR = (F1 + F2) + (F1 - F2) + (F1 * F2) + (F1 / F2) + (-F2);
\tfloat64 DR = (D1 + D2) + (D1 - D2) + (D1 * D2) + (D1 / D2) + (-D2);
\treturn int(FR) + int(DR);
}""",
            str((12 + 6 + 27 + 3 - 3) + (20 + 12 + 64 + 4 - 4)),
        ),
        PositiveCase(
            "JitOpSignZeroExtendConversions",
            """\
int JitOpSignZeroExtendConversions()
{
\tint8 S8 = -5;
\tint16 S16 = -10;
\tuint8 U8 = 200;
\tuint16 U16 = 300;
\tint64 Wide = int64(S8) + int64(S16) + int64(U8) + int64(U16);
\treturn int(Wide);
}""",
            str(-5 - 10 + 200 + 300),
        ),
        PositiveCase(
            "JitOpBitwiseAndShifts",
            """\
int JitOpBitwiseAndShifts()
{
\tuint A = 0xF0;
\tuint B = 0x3C;
\tuint R = ((A & B) | (A ^ B)) + (B << 1) + (A >>> 2);
\treturn int(R);
}""",
            str(((0xF0 & 0x3C) | (0xF0 ^ 0x3C)) + (0x3C << 1) + (0xF0 >> 2)),
        ),
    )
    return PositiveGroup(
        version_tag="jit-opcode-direct-breadth",
        summary="Direct arithmetic, bitwise, shift, conversion, and 32/64-bit float/int JIT opcode coverage.",
        cases=cases,
        extra_topics=("JIT", "OpcodeDirect"),
        dual_opt_parity=True,
    )


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="JITOpcodeDirect",
        summary="Direct VM/JIT bytecode opcode breadth across int8..uint64 and float32/float64.",
        positive_groups=[_build_direct_opcodes_group()],
        domain_topic="GeneratedCore",
        dual_opt_parity=True,
    )
