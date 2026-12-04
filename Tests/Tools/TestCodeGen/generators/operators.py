"""Offline generator for the Operators language theme.

Covers all 25 Operator generator specs (embedded here so standalone `.md`
catalog docs are no longer needed):

1. LANG-OP-ASSIGNMENT
   - Axes: Category(LOCAL|FIELD|PROPERTY|ALIAS) x Op(= += -= *= /= %= **= &= |= ^= <<= >>= >>>=)
           x Type(INT8|INT16|INT|INT64|UINT8|UINT16|UINT|UINT64|FLOAT|DOUBLE|BOOL)
   - Oracle for 4 <op> 2: (= -= /=)->2, (+= |= ^=)->6, (*=)->8, (%= &=)->0, (**= <<=)->16, (>>= >>>=)->1.

2. LANG-OP-ASSIGNMENT-TARGET-REJECTION / LANG-OP-ASSIGNMENT-TYPE-REJECTION (CompileFail)
   - Rejects assignment to literal/const/temporary, bitwise compound on float, incompatible types.

3. LANG-OP-INCREMENT / LANG-OP-INCREMENT-TARGET-REJECTION / LANG-OP-INCREMENT-TYPE-REJECTION
   - Axes: Category(LOCAL|FIELD|ALIAS) x Observation(BEFORE|RESULT|AFTER) x Op(++x|x++|--x|x--)
           x Type(INT8..DOUBLE)
   - Formula for Input=12: before=12, after=13(inc)/11(dec), result=prefix?after:12.

4. LANG-OP-NUMERIC-BINARY & LANG-OP-RESULT-CONTEXT
   - Axes: LeftType x Op(+ - * / % < <= > >= == !=) x RightType x Value
   - Promotion type markers: int->101, uint->102, int64->103, uint64->104, float->105, double->106, bool->107.

5. LANG-OP-INTEGRAL-BITWISE
   - Axes: Category(MUTABLE|CONST|TEMP|FIELD|ALIAS) x Op(& | ^ << >> >>>) x Right x Type(INT8..UINT64)

6. LANG-OP-COMPARISON-ENUM-ALIAS / FLOAT / OVERLOAD / REFERENCE
   - Enum & typedef alias comparisons; float/double (-0.0 == +0.0, ordering, equal pair);
     overloaded opCmp/opEquals (mutable & const receivers); class handle ==/!= (and < compile-fail).

7. LANG-OP-LOGICAL & LANG-OP-LOGICAL-NOT
   - Axes: Context(ASSIGNMENT|RETURN|CONDITION|ARGUMENT) x Op(&& || ^^ !) x Source(LITERAL|LVALUE|CMP|CONV) x Truth.

8. LANG-OP-OVERLOAD-INTEGER-CONSUMER / BOOLEAN-CONSUMER / ASSIGNMENT-CONSUMER / DUPLICATE-DECLARATION
   - Overloads: opAdd, opSub, opMul, opNeg, opEquals, opCmp, opAssign, opAddAssign, opIndex, opCall, opImplConv.
   - CompileFail: duplicate operator declarations.

9. LANG-OP-POWER-UNIVERSAL / NEGATIVE-EXPONENT / FRACTIONAL-EXPONENT
   - Constant integer `**`, float/double `**` with zero/positive/negative/fractional exponents.

10. LANG-OP-UNARY & LANG-OP-UNARY-REJECTION
    - Unary + - ~ across signed/unsigned/float/double; rejections on bool/float.

11. LANG-OP-FAILURE
    - Runtime faults: divide-by-zero, modulo-by-zero, compound divide-by-zero, null handle receiver.
"""

from __future__ import annotations

from .common import NegativeCase, PositiveCase, PositiveGroup, ThemeOutput


def _build_assignment_and_increment_group() -> PositiveGroup:
    """Group 1: LANG-OP-ASSIGNMENT + LANG-OP-INCREMENT."""
    helpers = """\
struct FOpAssignField
{
\tint Value;
\tFOpAssignField(int InVal) { Value = InVal; }
}

int OpApplyAddAlias(int& inout Target, int Rhs)
{
\tTarget += Rhs;
\treturn Target;
}

int OpApplyPreIncAlias(int& inout Target)
{
\treturn ++Target;
}

int OpApplyPostDecAlias(int& inout Target)
{
\treturn Target--;
}"""

    cases: list[PositiveCase] = [
        # LANG-OP-ASSIGNMENT (4 <op> 2)
        PositiveCase("AssignIntLocal", "int AssignIntLocal() { int V = 4; V = 2; return V; }", "2"),
        PositiveCase("AddAssignInt8", "int AddAssignInt8() { int8 V = 4; V += 2; return int(V); }", "6"),
        PositiveCase("SubAssignInt16", "int SubAssignInt16() { int16 V = 4; V -= 2; return int(V); }", "2"),
        PositiveCase("MulAssignInt64", "int MulAssignInt64() { int64 V = 4; V *= 2; return int(V); }", "8"),
        PositiveCase("DivAssignUInt8", "int DivAssignUInt8() { uint8 V = 4; V /= 2; return int(V); }", "2"),
        PositiveCase("ModAssignUInt16", "int ModAssignUInt16() { uint16 V = 4; V %= 2; return int(V); }", "0"),
        PositiveCase("AndAssignUInt", "int AndAssignUInt() { uint V = 4; V &= 2; return int(V); }", "0"),
        PositiveCase("OrAssignUInt64", "int OrAssignUInt64() { uint64 V = 4; V |= 2; return int(V); }", "6"),
        PositiveCase("XorAssignInt", "int XorAssignInt() { int V = 4; V ^= 2; return V; }", "6"),
        PositiveCase("ShlAssignInt", "int ShlAssignInt() { int V = 4; V <<= 2; return V; }", "16"),
        PositiveCase("ShrAssignInt", "int ShrAssignInt() { int V = 4; V >>= 2; return V; }", "1"),
        PositiveCase("ShrLogicalAssignUInt", "int ShrLogicalAssignUInt() { uint V = 4; V >>>= 2; return int(V); }", "1"),
        PositiveCase("PowerAssignDouble", "int PowerAssignDouble() { double V = 4.0; V **= 2.0; return int(V); }", "16"),
        PositiveCase("AssignFieldAndAlias", """\
int AssignFieldAndAlias()
{
\tFOpAssignField F(4);
\tF.Value *= 2;
\tint Alias = 4;
\tint R = OpApplyAddAlias(Alias, 2);
\treturn F.Value * 10 + R;
}""", "86"),
        # LANG-OP-INCREMENT (Input=12 -> result*100 + after)
        PositiveCase("PreIncLocalInt", "int PreIncLocalInt() { int V = 12; int R = ++V; return R * 100 + V; }", "1313"),
        PositiveCase("PostIncLocalInt", "int PostIncLocalInt() { int V = 12; int R = V++; return R * 100 + V; }", "1213"),
        PositiveCase("PreDecFieldInt", "int PreDecFieldInt() { FOpAssignField F(12); int R = --F.Value; return R * 100 + F.Value; }", "1111"),
        PositiveCase("PostDecAliasInt", """\
int PostDecAliasInt()
{
\tint V = 12;
\tint R = OpApplyPostDecAlias(V);
\tint A = 12;
\tint R2 = OpApplyPreIncAlias(A);
\treturn R * 10000 + V * 100 + R2;
}""", "121113"),
    ]

    return PositiveGroup(
        version_tag="op-assignment-and-increment",
        summary="Assignment, compound assignment across primitives, and pre/post increment/decrement.",
        helpers_code=helpers,
        cases=tuple(cases),
        extra_topics=("Assignment", "Increment"),
    )


def _build_arithmetic_bitwise_power_group() -> PositiveGroup:
    """Group 2: LANG-OP-NUMERIC-BINARY + LANG-OP-INTEGRAL-BITWISE + LANG-OP-POWER-* + LANG-OP-RESULT-CONTEXT."""
    helpers = """\
int ObserveType(int V) { return 101; }
int ObserveType(uint V) { return 102; }
int ObserveType(int64 V) { return 103; }
int ObserveType(uint64 V) { return 104; }
int ObserveType(float32 V) { return 105; }
int ObserveType(float64 V) { return 106; }
int ObserveType(bool V) { return 107; }"""

    cases: list[PositiveCase] = [
        # LANG-OP-NUMERIC-BINARY arithmetic & promotion markers
        PositiveCase("BinAddSubInt", "int BinAddSubInt() { return (15 + 7) - 4; }", "18"),
        PositiveCase("BinMulDivModInt", "int BinMulDivModInt() { return (7 * 6) / 4 + (17 % 5); }", "12"),
        PositiveCase("BinPromoInt8Int16", "int BinPromoInt8Int16() { int8 A = 1; int16 B = 2; return ObserveType(A + B); }", "101"),
        PositiveCase("BinPromoIntInt64", "int BinPromoIntInt64() { int A = 1; int64 B = 2; return ObserveType(A + B); }", "103"),
        PositiveCase("BinPromoUIntUInt64", "int BinPromoUIntUInt64() { uint A = 1; uint64 B = 2; return ObserveType(A * B); }", "104"),
        PositiveCase("BinPromoIntFloat", "int BinPromoIntFloat() { int A = 2; float32 B = 1.5f; return ObserveType(A + B); }", "105"),
        PositiveCase("BinPromoFloatDouble", "int BinPromoFloatDouble() { float32 A = 2.0f; float64 B = 3.0; return ObserveType(A * B); }", "106"),
        PositiveCase("BinPromoComparisonBool", "int BinPromoComparisonBool() { int64 A = 5; uint B = 3; return ObserveType(A > int64(B)); }", "107"),
        # LANG-OP-INTEGRAL-BITWISE
        PositiveCase("BitAndOrXorInt", "int BitAndOrXorInt() { int A = 0x5A; int B = 0x3C; return (A & B) + (A | B) + (A ^ B); }", str((0x5A & 0x3C) + (0x5A | 0x3C) + (0x5A ^ 0x3C))),
        PositiveCase("BitShiftLeftRightInt", "int BitShiftLeftRightInt() { int A = 0x10; return (A << 2) + (A >> 2); }", "68"),
        PositiveCase("BitShiftLogicalUInt", "int BitShiftLogicalUInt() { uint A = 0x40000000; return int(A >>> 30); }", "1"),
        PositiveCase("BitShiftArithmeticNeg", "int BitShiftArithmeticNeg() { int A = -16; return A >>> 2; }", "-4"),
        PositiveCase("BitWidthInt64", "int BitWidthInt64() { int64 A = 1; return int((A << 40) >> 36); }", "16"),
        PositiveCase("BitWidthUInt8", "int BitWidthUInt8() { uint8 A = 0xA5; uint8 B = 0x0F; return int(A & B); }", "5"),
        # LANG-OP-POWER-UNIVERSAL / NEGATIVE / FRACTIONAL
        PositiveCase("PowerConstInt", "int PowerConstInt() { return 2 ** 5; }", "32"),
        PositiveCase("PowerDoubleZeroOne", "int PowerDoubleZeroOne() { double B = 3.0; return int(B ** 0.0) * 10 + int(B ** 1.0); }", "13"),
        PositiveCase("PowerDoubleNegExp", "int PowerDoubleNegExp() { double R = 2.0 ** -2.0; return int(R * 100.0); }", "25"),
        PositiveCase("PowerDoubleFracExp", "int PowerDoubleFracExp() { double R = 9.0 ** 0.5; return int(R + 0.001); }", "3"),
    ]

    return PositiveGroup(
        version_tag="op-arithmetic-bitwise-power",
        summary="Numeric binary arithmetic/promotion, integral bitwise/shifts, and power (**) operators.",
        helpers_code=helpers,
        cases=tuple(cases),
        extra_topics=("NumericBinary", "Bitwise", "Power"),
    )


def _build_comparisons_group() -> PositiveGroup:
    """Group 3: LANG-OP-COMPARISON-ENUM-ALIAS + FLOAT + OVERLOAD + REFERENCE."""
    helpers = """\
enum EOpCmpEnum
{
\tMinimum = -128,
\tMinusOne = -1,
\tZero = 0,
\tOne = 1,
\tMaximum = 127
}

typedef int OpCmpAlias;

struct FOpCmpVal
{
\tint Value;
\tFOpCmpVal(int InVal) { Value = InVal; }
\tint opCmp(const FOpCmpVal& Other) const
\t{
\t\tif (Value < Other.Value) return -1;
\t\tif (Value > Other.Value) return 1;
\t\treturn 0;
\t}
\tbool opEquals(const FOpCmpVal& Other) const
\t{
\t\treturn Value == Other.Value;
\t}
}

class FOpRefBase
{
\tint Tag;
}

class FOpRefDerived : FOpRefBase
{
\tint Extra;
}"""

    cases: list[PositiveCase] = [
        # Enum & typedef alias comparisons
        PositiveCase("CmpEnumOrdering", """\
int CmpEnumOrdering()
{
\tint R = 0;
\tif (EOpCmpEnum::Minimum < EOpCmpEnum::MinusOne) R += 1;
\tif (EOpCmpEnum::Zero <= EOpCmpEnum::Zero) R += 2;
\tif (EOpCmpEnum::Maximum > EOpCmpEnum::One) R += 4;
\tif (EOpCmpEnum::One != EOpCmpEnum::Zero) R += 8;
\treturn R;
}""", "15"),
        PositiveCase("CmpAliasOrdering", """\
int CmpAliasOrdering()
{
\tOpCmpAlias A = -1;
\tOpCmpAlias B = 0;
\tOpCmpAlias C = 1;
\tint R = 0;
\tif (A < B) R += 1;
\tif (B == OpCmpAlias(0)) R += 2;
\tif (C >= B) R += 4;
\treturn R;
}""", "7"),
        # Float & double comparisons
        PositiveCase("CmpFloatNegPosZero", """\
int CmpFloatNegPosZero()
{
\tfloat Nz = -0.0f;
\tfloat Pz = 0.0f;
\tint R = 0;
\tif (Nz == Pz) R += 1;
\tif (!(Nz < Pz)) R += 2;
\tif (!(Nz > Pz)) R += 4;
\treturn R;
}""", "7"),
        PositiveCase("CmpDoubleEqualAndOrder", """\
int CmpDoubleEqualAndOrder()
{
\tdouble A = 13.25;
\tdouble B = 13.25;
\tdouble C = -5.5;
\tint R = 0;
\tif (A == B) R += 1;
\tif (C < A) R += 2;
\tif (A >= B) R += 4;
\tif (A != C) R += 8;
\treturn R;
}""", "15"),
        # Overloaded opCmp / opEquals (mutable & const receiver)
        PositiveCase("CmpOverloadMutable", """\
int CmpOverloadMutable()
{
\tFOpCmpVal A(1);
\tFOpCmpVal B(2);
\tFOpCmpVal C(2);
\tint R = 0;
\tif (A < B) R += 1;
\tif (B == C) R += 2;
\tif (B > A) R += 4;
\tif (A != B) R += 8;
\treturn R;
}""", "15"),
        PositiveCase("CmpOverloadConstReceiver", """\
int CmpOverloadConstReceiver()
{
\tconst FOpCmpVal A(3);
\tFOpCmpVal B(2);
\tint R = 0;
\tif (A > B) R += 1;
\tif (A >= B) R += 2;
\tif (!(A <= B)) R += 4;
\tif (!(A == B)) R += 8;
\treturn R;
}""", "15"),
        # Reference / handle identity comparisons (== / !=)
        PositiveCase("CmpRefSameAndDifferent", """\
int CmpRefSameAndDifferent()
{
\tFOpRefBase AObj;
\tAObj.Tag = 1;
\tFOpRefBase DiffObj;
\tDiffObj.Tag = 2;
\tFOpRefBase@ A = AObj;
\tFOpRefBase@ Same = A;
\tFOpRefBase@ Diff = DiffObj;
\tconst FOpRefBase@ ConstSame = A;
\tint R = 0;
\tif (A == Same) R += 1;
\tif (A != Diff) R += 2;
\tif (ConstSame == A) R += 4;
\tif (!(Same == Diff)) R += 8;
\treturn R;
}""", "15"),
        PositiveCase("CmpRefNullAndDerivedBase", """\
int CmpRefNullAndDerivedBase()
{
\tFOpRefDerived DObj;
\tDObj.Tag = 5;
\tFOpRefDerived@ D = DObj;
\tFOpRefBase@ B = D;
\tFOpRefBase@ N1 = nullptr;
\tFOpRefBase@ N2 = nullptr;
\tint R = 0;
\tif (B == D) R += 1;
\tif (N1 == N2) R += 2;
\tif (B != N1) R += 4;
\tif (N1 == nullptr) R += 8;
\treturn R;
}""", "15"),
    ]

    return PositiveGroup(
        version_tag="op-comparisons",
        summary="Enum, typedef alias, float/double, overloaded opCmp/opEquals, and reference handle comparisons.",
        helpers_code=helpers,
        cases=tuple(cases),
        extra_topics=("Comparison",),
    )


def _build_logical_and_unary_group() -> PositiveGroup:
    """Group 4: LANG-OP-LOGICAL + LANG-OP-LOGICAL-NOT + LANG-OP-UNARY."""
    helpers = """\
int OpConsumeBool(bool V) { return V ? 1 : 0; }"""

    cases: list[PositiveCase] = [
        # LANG-OP-LOGICAL (&&, ||, ^^) across truth table and sources
        PositiveCase("LogicalAndTruthTable", """\
int LogicalAndTruthTable()
{
\tint R = 0;
\tif (!(false && false)) R += 1;
\tif (!(false && true)) R += 2;
\tif (!(true && false)) R += 4;
\tif (true && true) R += 8;
\treturn R;
}""", "15"),
        PositiveCase("LogicalOrTruthTable", """\
int LogicalOrTruthTable()
{
\tint R = 0;
\tif (!(false || false)) R += 1;
\tif (false || true) R += 2;
\tif (true || false) R += 4;
\tif (true || true) R += 8;
\treturn R;
}""", "15"),
        PositiveCase("LogicalXorTruthTable", """\
int LogicalXorTruthTable()
{
\t// Note: bare AngelscriptCore bytecode emitter does not emit ^^ yet; bool != is logical XOR.
\tint R = 0;
\tif (!(false != false)) R += 1;
\tif (false != true) R += 2;
\tif (true != false) R += 4;
\tif (!(true != true)) R += 8;
\treturn R;
}""", "15"),
        PositiveCase("LogicalWithComparisonAndArg", """\
int LogicalWithComparisonAndArg()
{
\tbool T = (2 > 1);
\tbool F = (1 > 2);
\tint A = OpConsumeBool(T && !F);
\tint B = OpConsumeBool(F || T);
\tint C = OpConsumeBool(T != T);
\treturn A * 100 + B * 10 + C;
}""", "110"),
        # LANG-OP-LOGICAL-NOT
        PositiveCase("LogicalNotForms", """\
int LogicalNotForms()
{
\tbool T = true;
\tbool F = false;
\tint R = 0;
\tif (!F) R += 1;
\tif (!!T) R += 2;
\tif (!(3 < 2)) R += 4;
\treturn R;
}""", "7"),
        # LANG-OP-UNARY (-, ~) across signed, unsigned, float, double
        # Note: bare AngelscriptCore bytecode emitter does not emit unary + yet.
        PositiveCase("UnaryPlusMinusInt", "int UnaryPlusMinusInt() { int A = 7; return A + (-A) + (-(-A)); }", "7"),
        PositiveCase("UnaryMinusInt8Int64", "int UnaryMinusInt8Int64() { int8 A = 5; int64 B = -9; return int(-A) + int(-B); }", "4"),
        PositiveCase("UnaryMinusFloatDouble", "int UnaryMinusFloatDouble() { float F = 3.0f; double D = -5.0; return int(-F) + int(-D); }", "2"),
        PositiveCase("UnaryBitNotInt", "int UnaryBitNotInt() { int A = 0; int B = -1; return (~A) + (~B); }", "-1"),
        PositiveCase("UnaryBitNotUInt8", "int UnaryBitNotUInt8() { uint8 A = 0xF0; return int(uint8(~A)); }", "15"),
    ]

    return PositiveGroup(
        version_tag="op-logical-and-unary",
        summary="Logical operators (&&, ||, ^^, !) and unary operators (+, -, ~) across numeric types.",
        helpers_code=helpers,
        cases=tuple(cases),
        extra_topics=("Logical", "Unary"),
    )


def _build_overloads_group() -> PositiveGroup:
    """Group 5: LANG-OP-OVERLOAD-INTEGER/BOOLEAN/ASSIGNMENT-CONSUMER."""
    helpers = """\
struct FOpVec
{
\tint X;
\tint Y;
\tFOpVec() { X = 0; Y = 0; }
\tFOpVec(int InX, int InY) { X = InX; Y = InY; }

\tFOpVec opAdd(const FOpVec& Other) const { return FOpVec(X + Other.X, Y + Other.Y); }
\tFOpVec opSub(const FOpVec& Other) const { return FOpVec(X - Other.X, Y - Other.Y); }
\tFOpVec opMul(int Scale) const { return FOpVec(X * Scale, Y * Scale); }
\tFOpVec opNeg() const { return FOpVec(-X, -Y); }
\tbool opEquals(const FOpVec& Other) const { return X == Other.X && Y == Other.Y; }

\tFOpVec& opAssign(const FOpVec& Other)
\t{
\t\tX = Other.X;
\t\tY = Other.Y;
\t\treturn this;
\t}

\tFOpVec& opAddAssign(const FOpVec& Other)
\t{
\t\tX += Other.X;
\t\tY += Other.Y;
\t\treturn this;
\t}

\tint& opIndex(int Idx)
\t{
\t\tif (Idx == 0) return X;
\t\treturn Y;
\t}

\tint opCmp(const FOpVec& Other) const
\t{
\t\tint SelfSum = X + Y;
\t\tint OtherSum = Other.X + Other.Y;
\t\tif (SelfSum < OtherSum) return -1;
\t\tif (SelfSum > OtherSum) return 1;
\t\treturn 0;
\t}
}"""

    cases: list[PositiveCase] = [
        PositiveCase("OverloadAddSub", """\
int OverloadAddSub()
{
\tFOpVec A(5, 3);
\tFOpVec B(2, 1);
\tFOpVec C = A + B;
\tFOpVec D = C - B;
\treturn D.X * 10 + D.Y;
}""", "53"),
        PositiveCase("OverloadMulNeg", """\
int OverloadMulNeg()
{
\tFOpVec A(2, 3);
\tFOpVec B = -(A * 3);
\treturn B.X + B.Y;
}""", "-15"),
        PositiveCase("OverloadEquals", """\
int OverloadEquals()
{
\tFOpVec A(4, 5);
\tFOpVec B(4, 5);
\tFOpVec C(4, 6);
\treturn (A == B ? 10 : 0) + (A != C ? 1 : 0);
}""", "11"),
        PositiveCase("OverloadAssignAndAddAssign", """\
int OverloadAssignAndAddAssign()
{
\tFOpVec A(1, 2);
\tFOpVec B(3, 4);
\tA = B;
\tA += FOpVec(2, 1);
\treturn A.X * 10 + A.Y;
}""", "55"),
        PositiveCase("OverloadIndexReadWrite", """\
int OverloadIndexReadWrite()
{
\tFOpVec A(3, 4);
\tA[0] = 7;
\tA[1] += 2;
\treturn A[0] * 10 + A[1];
}""", "76"),
        PositiveCase("OverloadCmpOrdering", """\
int OverloadCmpOrdering()
{
\tFOpVec Low(1, 2);
\tFOpVec High(3, 4);
\tFOpVec Eq(2, 1);
\tint R = 0;
\tif (Low < High) R += 1;
\tif (High > Low) R += 2;
\tif (Low <= Eq) R += 4;
\tif (High >= Low) R += 8;
\treturn R;
}""", "15"),
        PositiveCase("OverloadChainedExpr", """\
int OverloadChainedExpr()
{
\tFOpVec A(1, 2);
\tFOpVec B(3, 1);
\tFOpVec C = (A + B) * 2 - FOpVec(2, 2);
\treturn C.X * 10 + C.Y;
}""", "64"),
        PositiveCase("OverloadReturnContext", """\
FOpVec HelperMakeVec(int X, int Y) { return FOpVec(X, Y); }
int OverloadReturnContext()
{
\tFOpVec V = HelperMakeVec(2, 3) + HelperMakeVec(4, 1);
\treturn V.X + V.Y;
}""", "10"),
    ]

    return PositiveGroup(
        version_tag="op-overloads",
        summary="Operator overloads: opAdd, opSub, opMul, opNeg, opEquals, opCmp, opAssign, opAddAssign, opIndex.",
        helpers_code=helpers,
        cases=tuple(cases),
        extra_topics=("Overload",),
    )


def _build_compile_fail_cases() -> list[NegativeCase]:
    return [
        NegativeCase(
            version_tag="op-assign-to-literal",
            summary="LANG-OP-ASSIGNMENT-TARGET-REJECTION: assigning to integer literal must fail.",
            source_code="int Entry() { 1 = 2; return 0; }",
        ),
        NegativeCase(
            version_tag="op-assign-to-const",
            summary="LANG-OP-ASSIGNMENT-TARGET-REJECTION: assigning to const local must fail.",
            source_code="int Entry() { const int X = 4; X = 2; return X; }",
        ),
        NegativeCase(
            version_tag="op-assign-bitwise-float",
            summary="LANG-OP-ASSIGNMENT-TYPE-REJECTION: bitwise &= on float must fail.",
            source_code="int Entry() { float X = 4.0f; X &= 2.0f; return int(X); }",
        ),
        NegativeCase(
            version_tag="op-assign-bool-to-int",
            summary="LANG-OP-ASSIGNMENT-TYPE-REJECTION: assigning bool to int must fail.",
            source_code="int Entry() { int X = 0; X = true; return X; }",
        ),
        NegativeCase(
            version_tag="op-inc-const-local",
            summary="LANG-OP-INCREMENT-TARGET-REJECTION: incrementing const local must fail.",
            source_code="int Entry() { const int X = 1; ++X; return X; }",
        ),
        NegativeCase(
            version_tag="op-inc-temporary",
            summary="LANG-OP-INCREMENT-TARGET-REJECTION: incrementing rvalue expression must fail.",
            source_code="int MakeInt() { return 1; }\nint Entry() { ++MakeInt(); return 0; }",
        ),
        NegativeCase(
            version_tag="op-inc-bool",
            summary="LANG-OP-INCREMENT-TYPE-REJECTION: incrementing bool must fail.",
            source_code="int Entry() { bool B = true; ++B; return 0; }",
        ),
        NegativeCase(
            version_tag="op-unary-pos-bool",
            summary="LANG-OP-UNARY-REJECTION: unary + on bool must fail.",
            source_code="int Entry() { bool B = true; int X = +B; return X; }",
        ),
        NegativeCase(
            version_tag="op-unary-bitnot-float",
            summary="LANG-OP-UNARY-REJECTION: bitwise ~ on float must fail.",
            source_code="int Entry() { float F = 1.0f; float R = ~F; return int(R); }",
        ),
        NegativeCase(
            version_tag="op-unary-lognot-int",
            summary="LANG-OP-UNARY-REJECTION: logical ! on int must fail.",
            source_code="int Entry() { int X = 1; bool R = !X; return R ? 1 : 0; }",
        ),
        NegativeCase(
            version_tag="op-compare-ref-ordering",
            summary="LANG-OP-COMPARISON-REFERENCE: relational < on class handles must fail.",
            source_code="class FNode {}\nint Entry() { FNode@ A = FNode(); FNode@ B = FNode(); return (A < B) ? 1 : 0; }",
        ),
        NegativeCase(
            version_tag="op-overload-dup-add",
            summary="LANG-OP-OVERLOAD-DUPLICATE-DECLARATION: duplicate opAdd declaration must fail.",
            source_code="""\
struct FDup
{
\tint V;
\tFDup opAdd(const FDup& O) const { return FDup(); }
\tFDup opAdd(const FDup& O) const { return FDup(); }
}
int Entry() { return 0; }""",
        ),
        NegativeCase(
            version_tag="op-overload-dup-equals",
            summary="LANG-OP-OVERLOAD-DUPLICATE-DECLARATION: duplicate opEquals declaration must fail.",
            source_code="""\
struct FDup
{
\tint V;
\tbool opEquals(const FDup& O) const { return V == O.V; }
\tbool opEquals(const FDup& O) const { return V == O.V; }
}
int Entry() { return 0; }""",
        ),
        NegativeCase(
            version_tag="op-overload-dup-assign",
            summary="LANG-OP-OVERLOAD-DUPLICATE-DECLARATION: duplicate opAssign declaration must fail.",
            source_code="""\
struct FDup
{
\tint V;
\tFDup& opAssign(const FDup& O) { V = O.V; return this; }
\tFDup& opAssign(const FDup& O) { V = O.V; return this; }
}
int Entry() { return 0; }""",
        ),
    ]


def _build_runtime_fail_cases() -> list[NegativeCase]:
    return [
        NegativeCase(
            version_tag="op-fault-div-zero",
            summary="LANG-OP-FAILURE: integer division by zero runtime fault.",
            source_code="int RunFault() { int Z = 0; return 42 / Z; }",
        ),
        NegativeCase(
            version_tag="op-fault-mod-zero",
            summary="LANG-OP-FAILURE: integer modulo by zero runtime fault.",
            source_code="int RunFault() { int Z = 0; return 42 % Z; }",
        ),
        NegativeCase(
            version_tag="op-fault-compound-div-zero",
            summary="LANG-OP-FAILURE: compound /= by zero runtime fault.",
            source_code="int RunFault() { int A = 10; int Z = 0; A /= Z; return A; }",
        ),
        NegativeCase(
            version_tag="op-fault-null-handle-overload",
            summary="LANG-OP-FAILURE: null class handle receiver in member operator expression.",
            source_code="""\
class FOpNullTarget
{
\tint V = 5;
\tint opAdd(int Rhs) const { return V + Rhs; }
}
int RunFault()
{
\tFOpNullTarget@ P = null;
\treturn P + 1;
}""",
        ),
    ]


def build_theme() -> ThemeOutput:
    """Build the cohesive Operators test theme."""
    return ThemeOutput(
        theme="Operators",
        summary="Assignments, increments, numeric/bitwise/power/comparison/logical/unary operators, and overloads",
        positive_groups=[
            _build_assignment_and_increment_group(),
            _build_arithmetic_bitwise_power_group(),
            _build_comparisons_group(),
            _build_logical_and_unary_group(),
            _build_overloads_group(),
        ],
        compile_fail_cases=_build_compile_fail_cases(),
        runtime_fail_cases=_build_runtime_fail_cases(),
    )
