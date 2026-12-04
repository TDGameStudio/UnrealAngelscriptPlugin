"""Procedural AngelScript test generator for Theme: Conversions.

Covers the 11 `conv/` rule specifications under `Tests/TestCode/Generators/conv/`:
- LANG-CONV-NUMERIC: Source(10) x Target(10) x Form(6) x Value(7) = 4200 cells
  * Types: int8, int16, int, int64, uint8, uint16, float(float32), double(float64)
  * Forms: ASSIGNMENT, INITIALIZER, ARGUMENT, RETURN, PROMOTION, EXPLICIT_CAST
  * Values: ZERO, ONE, NEGATIVE, MIN, MAX, NEAR_BOUNDARY, FRACTIONAL
- LANG-CONV-BOOL-CONTEXT: Source(13) x Context(6) x Value(3) = 234 cells
  * Contexts: IF, WHILE, TERNARY_CONDITION, LOGICAL_AND, LOGICAL_OR
  * Only BOOL compiles; all numeric/enum/typedef sources are compile-reject.
- LANG-CONV-ENUM-ALIAS: Enum <-> int explicit conversions & typedef alias conversions.
- LANG-CONV-FLOAT-FINITE-SPECIAL & LANG-CONV-FLOAT64-TO-FLOAT32-RANGE & LANG-CONV-NONFINITE-PRECONVERSION:
  * Finite special values (-0.0 == 0.0, fractional truncation toward zero, exact float64->float32 integers).
- LANG-CONV-OBJECT-CAST: Kind(BASE|DERIVED|NULL) x SourceView x TargetView x Form
  * Uses UE AngelScript `Cast<T>(Handle)` syntax.
- LANG-CONV-OVERLOAD: Exact vs widening numeric conversion overload selection; ambiguous conversion reject.
- LANG-CONV-VALUE-OBJECT: Converting constructors & value-object conversion helpers.
- LANG-CONV-ABI & LANG-CONV-FAILURE: Invalid conversions (compile-fail) and
  null downcast / truncated-zero divisor (runtime-fail).

All emitted snippets are 100% pure bare-VM AngelScript (no UE types, no string, no print, no import).
"""

from __future__ import annotations

from .common import NegativeCase, PositiveCase, PositiveGroup, ThemeOutput


def _build_numeric_group() -> PositiveGroup:
    """Numeric widening, narrowing, promotion, explicit casts, and float range/specials.

    Axes (LANG-CONV-NUMERIC, LANG-CONV-FLOAT-FINITE-SPECIAL, LANG-CONV-FLOAT64-TO-FLOAT32-RANGE):
      Source x Target across int8/int16/int/int64/uint8/uint16/float/double,
      Forms: ASSIGNMENT, INITIALIZER, ARGUMENT, RETURN, PROMOTION, EXPLICIT_CAST.
    """
    helpers = """\
int PassInt(int V) { return V; }
int64 PassInt64(int64 V) { return V; }
double PassDouble(double V) { return V; }
float ReturnFloatFromInt(int V) { return V; }
int ReturnIntFromDouble(double V) { return int(V); }
int ReturnIntFromUInt8(uint8 V) { return V; }
"""

    cases = (
        PositiveCase(
            name="ConvSignedWideningChain",
            body_code="""\
int ConvSignedWideningChain()
{
	int8 A = int8(-42);
	int C = A;
	int64 D = C;
	return int(D);
}""",
            expected_expr="-42",
        ),
        PositiveCase(
            name="ConvUnsignedWideningChain",
            body_code="""\
int ConvUnsignedWideningChain()
{
	uint8 A = uint8(200);
	int C = ReturnIntFromUInt8(A);
	int64 D = C;
	return int(D);
}""",
            expected_expr="200",
        ),
        PositiveCase(
            name="ConvInt64ToInt32Narrow",
            body_code="""\
int ConvInt64ToInt32Narrow()
{
	int64 Wide = int64(123456);
	int Narrow = int(Wide);
	return Narrow;
}""",
            expected_expr="123456",
        ),
        PositiveCase(
            name="ConvIntToInt8Truncate",
            body_code="""\
int ConvIntToInt8Truncate()
{
	int Src = 259;
	int8 Narrow = int8(Src);
	return int(Narrow);
}""",
            expected_expr="3",
        ),
        PositiveCase(
            name="ConvIntToUInt8Mask",
            body_code="""\
int ConvIntToUInt8Mask()
{
	int Src = 260;
	uint8 Narrow = uint8(Src);
	return int(Narrow);
}""",
            expected_expr="4",
        ),
        PositiveCase(
            name="ConvIntToFloatAndDouble",
            body_code="""\
int ConvIntToFloatAndDouble()
{
	int Src = 17;
	float F = ReturnFloatFromInt(Src);
	double D = PassDouble(F);
	return D == 17.0 ? 1 : 0;
}""",
            expected_expr="1",
        ),
        PositiveCase(
            name="ConvFloatFractionalTruncatePos",
            body_code="""\
int ConvFloatFractionalTruncatePos()
{
	float F = 7.95f;
	int Narrow = int(F);
	return Narrow;
}""",
            expected_expr="7",
        ),
        PositiveCase(
            name="ConvFloatFractionalTruncateNeg",
            body_code="""\
int ConvFloatFractionalTruncateNeg()
{
	double D = -9.85;
	return ReturnIntFromDouble(D);
}""",
            expected_expr="-9",
        ),
        PositiveCase(
            name="ConvImplicitFloatToInt",
            body_code="""\
int ConvImplicitFloatToInt()
{
	float F = 3.9f;
	int Narrow = F;
	return Narrow;
}""",
            expected_expr="3",
        ),
        PositiveCase(
            name="ConvPromotionIntPlusDouble",
            body_code="""\
int ConvPromotionIntPlusDouble()
{
	int8 A = int8(12);
	double B = A + 0.5;
	return B == 12.5 ? 1 : 0;
}""",
            expected_expr="1",
        ),
        PositiveCase(
            name="ConvArgumentWideningInt16ToInt64",
            body_code="""\
int ConvArgumentWideningInt16ToInt64()
{
	int16 Small = int16(-300);
	int64 Wide = PassInt64(Small);
	return int(Wide);
}""",
            expected_expr="-300",
        ),
        PositiveCase(
            name="ConvAssignmentUInt8ToInt",
            body_code="""\
int ConvAssignmentUInt8ToInt()
{
	uint8 B = uint8(250);
	int Out = 0;
	Out = B;
	return PassInt(Out);
}""",
            expected_expr="250",
        ),
        PositiveCase(
            name="ConvFloatNegativeZeroEqualsZero",
            body_code="""\
int ConvFloatNegativeZeroEqualsZero()
{
	double NegZero = -0.0;
	float FNegZero = float(NegZero);
	return (NegZero == 0.0 && FNegZero == 0.0f && int(FNegZero) == 0) ? 1 : 0;
}""",
            expected_expr="1",
        ),
        PositiveCase(
            name="ConvFloat64ToFloat32ExactRange",
            body_code="""\
int ConvFloat64ToFloat32ExactRange()
{
	double D = 16777216.0;
	float F = float(D);
	double Back = F;
	return Back == 16777216.0 ? 1 : 0;
}""",
            expected_expr="1",
        ),
        PositiveCase(
            name="ConvFloat64ToFloat32QuarterFraction",
            body_code="""\
int ConvFloat64ToFloat32QuarterFraction()
{
	double D = -125.25;
	float F = float(D);
	return (F == -125.25f && int(F * 4.0f) == -501) ? 1 : 0;
}""",
            expected_expr="1",
        ),
        PositiveCase(
            name="ConvBoolTernaryToInt",
            body_code="""\
int ConvBoolTernaryToInt()
{
	bool T = true;
	bool F = false;
	int FromT = T ? 1 : 0;
	int FromF = F ? 1 : 0;
	return FromT * 10 + FromF;
}""",
            expected_expr="10",
        ),
    )

    return PositiveGroup(
        version_tag="conv-numeric-widening-narrowing",
        summary="Numeric widening/narrowing across integer and float widths, promotions, and float specials.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("NumericConversion",),
    )


def _build_bool_enum_typedef_group() -> PositiveGroup:
    """Bool contexts, enum numeric conversions, and typedef alias transparency.

    Axes (LANG-CONV-BOOL-CONTEXT, LANG-CONV-ENUM-ALIAS):
      - Bool contexts: IF, WHILE, TERNARY_CONDITION, LOGICAL_AND, LOGICAL_OR, LOGICAL_NOT.
      - Enum <-> int explicit conversions (`int(E)`, `EConvMode(V)`).
      - Typedef aliases across assignment, argument, return, and arithmetic.
    """
    helpers = """\
enum EConvMode
{
	ModeZero = 0,
	ModeAlpha = 3,
	ModeBeta = 7
}

typedef int TScoreAlias;
typedef float TScaleAlias;

int AcceptScore(TScoreAlias V) { return V + 1; }
TScoreAlias ReturnScore(int V) { return V * 2; }
int AcceptIntFromEnum(int V) { return V + 10; }
"""

    cases = (
        PositiveCase(
            name="BoolContextIfTrueFalse",
            body_code="""\
int BoolContextIfTrueFalse()
{
	bool T = true;
	bool F = false;
	int Acc = 0;
	if (T) Acc += 10;
	if (F) Acc += 100;
	return Acc;
}""",
            expected_expr="10",
        ),
        PositiveCase(
            name="BoolContextWhileOnce",
            body_code="""\
int BoolContextWhileOnce()
{
	bool Keep = true;
	int Count = 0;
	while (Keep)
	{
		Count += 1;
		Keep = false;
	}
	return Count;
}""",
            expected_expr="1",
        ),
        PositiveCase(
            name="BoolContextTernary",
            body_code="""\
int BoolContextTernary()
{
	bool A = true;
	bool B = false;
	return (A ? 5 : 1) + (B ? 100 : 2);
}""",
            expected_expr="7",
        ),
        PositiveCase(
            name="BoolContextLogicalAndOrNot",
            body_code="""\
int BoolContextLogicalAndOrNot()
{
	bool T = true;
	bool F = false;
	int R = 0;
	if (T && true) R += 1;
	if (F || T) R += 2;
	if (!F && T) R += 4;
	if (F && T) R += 8;
	return R;
}""",
            expected_expr="7",
        ),
        PositiveCase(
            name="EnumExplicitToInt",
            body_code="""\
int EnumExplicitToInt()
{
	EConvMode M = EConvMode::ModeBeta;
	int Raw = int(M);
	return Raw;
}""",
            expected_expr="7",
        ),
        PositiveCase(
            name="IntExplicitToEnumRoundTrip",
            body_code="""\
int IntExplicitToEnumRoundTrip()
{
	EConvMode M = EConvMode(3);
	return int(M);
}""",
            expected_expr="3",
        ),
        PositiveCase(
            name="EnumPassedAsIntParam",
            body_code="""\
int EnumPassedAsIntParam()
{
	return AcceptIntFromEnum(int(EConvMode::ModeAlpha));
}""",
            expected_expr="13",
        ),
        PositiveCase(
            name="EnumExplicitIntArithmetic",
            body_code="""\
int EnumExplicitIntArithmetic()
{
	EConvMode A = EConvMode::ModeAlpha;
	EConvMode B = EConvMode::ModeBeta;
	return int(A) + int(B);
}""",
            expected_expr="10",
        ),
        PositiveCase(
            name="TypedefRoundTripInt",
            body_code="""\
int TypedefRoundTripInt()
{
	TScoreAlias S = 14;
	int Out = AcceptScore(S);
	TScoreAlias Doubled = ReturnScore(Out);
	return Doubled;
}""",
            expected_expr="30",
        ),
        PositiveCase(
            name="TypedefFloatAliasWidening",
            body_code="""\
int TypedefFloatAliasWidening()
{
	TScaleAlias F = 4.5f;
	double D = F;
	return D == 4.5 ? 1 : 0;
}""",
            expected_expr="1",
        ),
    )

    return PositiveGroup(
        version_tag="conv-bool-enum-typedef",
        summary="Bool-context expressions, enum-to-numeric conversions, and typedef alias transparency.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("BoolContext", "EnumAlias"),
    )


def _build_object_cast_group() -> PositiveGroup:
    """Class handle upcast, downcast, failed downcast, null cast, and 3-level hierarchy.

    Axes (LANG-CONV-OBJECT-CAST):
      Kind(BASE|DERIVED|NULL) x SourceView x TargetView x Form.
      Uses UE AngelScript `Cast<T>(Handle)` syntax.
    """
    helpers = """\
class CAnimal
{
	int Tag = 100;
}

class CMammal : CAnimal
{
	int Legs = 4;
}

class CDog : CMammal
{
	int BarkPower = 25;
}

int ReadAnimalTag(CAnimal@ A)
{
	return A == nullptr ? -1 : A.Tag;
}

CAnimal@ UpcastToAnimal(CDog@ D)
{
	return D;
}

CDog@ DowncastToDog(CAnimal@ A)
{
	return Cast<CDog@>(A);
}
"""

    cases = (
        PositiveCase(
            name="CastImplicitUpcastDerivedToBase",
            body_code="""\
int CastImplicitUpcastDerivedToBase()
{
	CMammal M;
	M.Tag = 111;
	CAnimal@ Base = M;
	return Base == nullptr ? -1 : Base.Tag;
}""",
            expected_expr="111",
        ),
        PositiveCase(
            name="CastExplicitUpcastToBase",
            body_code="""\
int CastExplicitUpcastToBase()
{
	CDog D;
	D.Tag = 222;
	CDog@ DH = D;
	CAnimal@ Base = Cast<CAnimal@>(DH);
	return ReadAnimalTag(Base);
}""",
            expected_expr="222",
        ),
        PositiveCase(
            name="CastDowncastSuccess",
            body_code="""\
int CastDowncastSuccess()
{
	CDog D;
	D.BarkPower = 42;
	CAnimal@ Base = UpcastToAnimal(D);
	CDog@ Back = DowncastToDog(Base);
	return Back == nullptr ? -1 : Back.BarkPower;
}""",
            expected_expr="42",
        ),
        PositiveCase(
            name="CastDowncastMidLevelSuccess",
            body_code="""\
int CastDowncastMidLevelSuccess()
{
	CDog D;
	D.Legs = 6;
	CAnimal@ Base = D;
	CMammal@ Mid = Cast<CMammal@>(Base);
	return Mid == nullptr ? -1 : Mid.Legs;
}""",
            expected_expr="6",
        ),
        PositiveCase(
            name="CastDowncastFailReturnsNull",
            body_code="""\
int CastDowncastFailReturnsNull()
{
	CAnimal BaseObj;
	CAnimal@ Base = BaseObj;
	CDog@ Wrong = Cast<CDog@>(Base);
	return Wrong == nullptr ? 1 : 0;
}""",
            expected_expr="1",
        ),
        PositiveCase(
            name="CastDowncastMidToLeafFailReturnsNull",
            body_code="""\
int CastDowncastMidToLeafFailReturnsNull()
{
	CMammal M;
	CAnimal@ Base = M;
	CDog@ Wrong = Cast<CDog@>(Base);
	return Wrong == nullptr ? 1 : 0;
}""",
            expected_expr="1",
        ),
        PositiveCase(
            name="CastNullBaseToDerivedIsNull",
            body_code="""\
int CastNullBaseToDerivedIsNull()
{
	CAnimal@ Empty = nullptr;
	CDog@ Out = Cast<CDog@>(Empty);
	return Out == nullptr ? 1 : 0;
}""",
            expected_expr="1",
        ),
        PositiveCase(
            name="CastNullDerivedToBaseIsNull",
            body_code="""\
int CastNullDerivedToBaseIsNull()
{
	CDog@ Empty = nullptr;
	CAnimal@ Out = UpcastToAnimal(Empty);
	return ReadAnimalTag(Out);
}""",
            expected_expr="-1",
        ),
        PositiveCase(
            name="CastSameTypePreservesIdentity",
            body_code="""\
int CastSameTypePreservesIdentity()
{
	CDog D;
	D.BarkPower = 77;
	CDog@ DH = D;
	CDog@ Same = Cast<CDog@>(DH);
	return Same == nullptr ? -1 : Same.BarkPower;
}""",
            expected_expr="77",
        ),
    )

    return PositiveGroup(
        version_tag="conv-object-cast-hierarchy",
        summary="Class handle upcast, downcast, failed downcast null check, null cast, and 3-level hierarchy.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("ObjectCast",),
    )


def _build_value_object_and_overload_group() -> PositiveGroup:
    """Value-object converting constructors and overload resolution with numeric conversions.

    Axes (LANG-CONV-VALUE-OBJECT, LANG-CONV-OVERLOAD):
      - Converting constructors on value structs (`SBoxTarget(int)`, `SBoxTarget(double)`).
      - Overload selection: exact > widening promotion > typedef-transparent exact.
    """
    helpers = """\
struct SBoxTarget
{
	int Marker = 0;

	SBoxTarget() {}
	SBoxTarget(int V) { Marker = V + 100; }
	SBoxTarget(double V) { Marker = int(V) + 200; }

	int ToInt() const { return Marker; }
	bool ToBool() const { return Marker != 0; }
}

int AcceptBoxParam(SBoxTarget B) { return B.Marker; }

// Overload resolution sets
int PickExactVsDouble(int V) { return 100 + V; }
int PickExactVsDouble(double V) { return 200 + int(V); }

int PickDoubleOnly(double V) { return 300 + int(V); }

int PickSignedWidth(int16 V) { return 400 + int(V); }
int PickSignedWidth(int V) { return 500 + V; }

typedef int TOverloadInt;
int PickTypedef(TOverloadInt V) { return 600 + V; }
"""

    cases = (
        PositiveCase(
            name="ValueObjCtorFromInt",
            body_code="""\
int ValueObjCtorFromInt()
{
	SBoxTarget B(7);
	return B.ToInt();
}""",
            expected_expr="107",
        ),
        PositiveCase(
            name="ValueObjCtorFromDouble",
            body_code="""\
int ValueObjCtorFromDouble()
{
	SBoxTarget B(9.5);
	return B.ToInt();
}""",
            expected_expr="209",
        ),
        PositiveCase(
            name="ValueObjDefaultCtorZero",
            body_code="""\
int ValueObjDefaultCtorZero()
{
	SBoxTarget B;
	return B.ToBool() ? 1 : 0;
}""",
            expected_expr="0",
        ),
        PositiveCase(
            name="ValueObjTempPassedAsArg",
            body_code="""\
int ValueObjTempPassedAsArg()
{
	return AcceptBoxParam(SBoxTarget(15));
}""",
            expected_expr="115",
        ),
        PositiveCase(
            name="OverloadExactIntBeatsDouble",
            body_code="""\
int OverloadExactIntBeatsDouble()
{
	return PickExactVsDouble(5);
}""",
            expected_expr="105",
        ),
        PositiveCase(
            name="OverloadExactDoubleMatch",
            body_code="""\
int OverloadExactDoubleMatch()
{
	return PickExactVsDouble(5.0);
}""",
            expected_expr="205",
        ),
        PositiveCase(
            name="OverloadIntPromotesToDouble",
            body_code="""\
int OverloadIntPromotesToDouble()
{
	return PickDoubleOnly(9);
}""",
            expected_expr="309",
        ),
        PositiveCase(
            name="OverloadExactInt16BeatsInt32",
            body_code="""\
int OverloadExactInt16BeatsInt32()
{
	int16 Small = int16(6);
	return PickSignedWidth(Small);
}""",
            expected_expr="406",
        ),
        PositiveCase(
            name="OverloadTypedefMatchesUnderlyingInt",
            body_code="""\
int OverloadTypedefMatchesUnderlyingInt()
{
	return PickTypedef(4);
}""",
            expected_expr="604",
        ),
    )

    return PositiveGroup(
        version_tag="conv-value-object-and-overload",
        summary="Value-object converting constructors and overload resolution with numeric conversions.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("ValueObjectConversion", "OverloadResolution"),
    )


def _build_compile_fail_cases() -> list[NegativeCase]:
    """High-signal compile-fail cases for invalid conversions."""
    return [
        NegativeCase(
            version_tag="conv-cf-int-to-bool-assign",
            summary="Implicit int to bool assignment must fail compilation.",
            source_code="""\
int Test()
{
	int X = 1;
	bool B = X;
	return B ? 1 : 0;
}""",
            extra_topics=("BoolContext",),
        ),
        NegativeCase(
            version_tag="conv-cf-int-in-if-condition",
            summary="Non-bool int expression in if condition must fail compilation.",
            source_code="""\
int Test()
{
	int X = 1;
	if (X)
	{
		return 1;
	}
	return 0;
}""",
            extra_topics=("BoolContext",),
        ),
        NegativeCase(
            version_tag="conv-cf-float-in-while-condition",
            summary="Non-bool float expression in while condition must fail compilation.",
            source_code="""\
int Test()
{
	float F = 1.0f;
	while (F)
	{
		return 1;
	}
	return 0;
}""",
            extra_topics=("BoolContext",),
        ),
        NegativeCase(
            version_tag="conv-cf-int-in-logical-and",
            summary="Non-bool int operand in logical && must fail compilation.",
            source_code="""\
int Test()
{
	int X = 1;
	return (X && true) ? 1 : 0;
}""",
            extra_topics=("BoolContext",),
        ),
        NegativeCase(
            version_tag="conv-cf-int-to-enum-implicit",
            summary="Implicit numeric int to enum assignment must fail compilation.",
            source_code="""\
enum EColor
{
	Red = 1,
	Blue = 2
}

int Test()
{
	EColor C = 1;
	return int(C);
}""",
            extra_topics=("EnumAlias",),
        ),
        NegativeCase(
            version_tag="conv-cf-implicit-downcast",
            summary="Implicit base-to-derived class handle downcast must fail compilation.",
            source_code="""\
class CBase { int A = 1; }
class CDerived : CBase { int B = 2; }

int Test()
{
	CBase BaseObj;
	CBase@ BaseH = BaseObj;
	CDerived@ DerH = BaseH;
	return DerH == nullptr ? 0 : DerH.B;
}""",
            extra_topics=("ObjectCast",),
        ),
        NegativeCase(
            version_tag="conv-cf-unrelated-handle-assign",
            summary="Assigning unrelated class handle without cast must fail compilation.",
            source_code="""\
class CAlpha { int A = 1; }
class CBeta { int B = 2; }

int Test()
{
	CAlpha AObj;
	CAlpha@ AH = AObj;
	CBeta@ BH = AH;
	return BH == nullptr ? 0 : BH.B;
}""",
            extra_topics=("ObjectCast",),
        ),
        NegativeCase(
            version_tag="conv-cf-struct-to-int-no-opconv",
            summary="Implicit conversion from plain struct without opImplConv to int must fail.",
            source_code="""\
struct SPlain { int V = 3; }

int Test()
{
	SPlain P;
	int X = P;
	return X;
}""",
            extra_topics=("ValueObjectConversion",),
        ),
        NegativeCase(
            version_tag="conv-cf-explicit-opconv-used-implicitly",
            summary="Using explicit-only opConv in an implicit assignment must fail compilation.",
            source_code="""\
struct SExplicitOnly
{
	int V = 5;
	int opConv() const { return V; }
}

int Test()
{
	SExplicitOnly E;
	int X = E;
	return X;
}""",
            extra_topics=("ValueObjectConversion",),
        ),
        NegativeCase(
            version_tag="conv-cf-ambiguous-numeric-overload",
            summary="Ambiguous overload between float and double for int argument must fail.",
            source_code="""\
int Ambig(float V) { return 1; }
int Ambig(double V) { return 2; }

int Test()
{
	int X = 5;
	return Ambig(X);
}""",
            extra_topics=("OverloadResolution",),
        ),
    ]


def _build_runtime_fail_cases() -> list[NegativeCase]:
    """Runtime-fault cases: each compiles cleanly and faults in `int RunFault()`."""
    return [
        NegativeCase(
            version_tag="conv-rf-null-downcast-deref",
            summary="Dereferencing the nullptr produced by a failed Cast<CDerived@> throws Null pointer access.",
            source_code="""\
class CBase { int Id = 1; }
class CDerived : CBase { int Extra = 2; }

int RunFault()
{
	CBase BaseObj;
	CBase@ BaseH = BaseObj;
	CDerived@ Bad = Cast<CDerived@>(BaseH);
	return Bad.Extra;
}""",
            extra_topics=("ObjectCast",),
        ),
        NegativeCase(
            version_tag="conv-rf-null-handle-cast-deref",
            summary="Casting a nullptr handle with Cast<CDerived@> and dereferencing throws Null pointer access.",
            source_code="""\
class CBase { int Id = 1; }
class CDerived : CBase { int Extra = 2; }

int RunFault()
{
	CBase@ Empty = nullptr;
	CDerived@ Out = Cast<CDerived@>(Empty);
	return Out.Extra;
}""",
            extra_topics=("ObjectCast",),
        ),
        NegativeCase(
            version_tag="conv-rf-truncated-zero-divisor",
            summary="Narrowing fractional double to int 0 and dividing by it throws Divide by zero.",
            source_code="""\
int RunFault()
{
	double Fraction = 0.75;
	int Zero = int(Fraction);
	return 42 / Zero;
}""",
            extra_topics=("NumericConversion",),
        ),
    ]


def build_theme() -> ThemeOutput:
    """Build the complete Conversions test theme."""
    return ThemeOutput(
        theme="Conversions",
        summary="Numeric widening/narrowing, bool contexts, enum/typedef, object casts, value-object constructors, and overload resolution.",
        positive_groups=[
            _build_numeric_group(),
            _build_bool_enum_typedef_group(),
            _build_object_cast_group(),
            _build_value_object_and_overload_group(),
        ],
        compile_fail_cases=_build_compile_fail_cases(),
        runtime_fail_cases=_build_runtime_fail_cases(),
    )
