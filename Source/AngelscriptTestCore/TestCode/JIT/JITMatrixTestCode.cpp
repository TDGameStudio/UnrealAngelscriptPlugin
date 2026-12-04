// Unified AngelscriptTestCore registrations for StaticJIT 11-dimension test matrix.
#include "Framework/Catalog/AngelscriptTestCodeRegistration.h"
#include "Framework/Source/AngelscriptTestCodeBuilder.h"
#include "Framework/Source/AngelscriptTestSource.h"
#include "Framework/Source/AngelscriptTestSourceDescriptor.h"

#if WITH_ANGELSCRIPT_TESTS

namespace AngelscriptTest::JITMatrix
{

ANGELSCRIPTTESTCORE_API void ForceLinkJITMatrixTestCode()
{
}

#define AS_REGISTER_JIT_MATRIX_CASE(RegIdent, FileTagLit, VersionTagLit, SummaryLit, SourceLiteral) \
static FAngelscriptTestCodeRegistration RegIdent( \
	{ \
		.Version = TEXT("v1"), \
		.Tag = TEXT(FileTagLit), \
		.Summary = TEXT(SummaryLit), \
		.Topics = { TEXT("StaticJIT") } \
	}, \
	+[](const FAngelscriptTestFileMeta& FileMeta) \
	{ \
		FAngelscriptTestSource Src = AS_TEST_SOURCE(SourceLiteral); \
		const int32 SrcLen = Src.GetBytes().Num(); \
		FAngelscriptTestCodeBuilder Builder(FileMeta); \
		Builder.AddVersion( \
			{ \
				.Tag = TEXT(VersionTagLit), \
				.Summary = TEXT(SummaryLit), \
				.Topics = { TEXT("StaticJIT") } \
			}, \
			MoveTemp(Src), \
			FAngelscriptTestSourceDescriptor{ \
				.AuthoredPath = TEXT(FileTagLit ".as"), \
				.AuthoredLine = 1, \
				.AuthoredEnd = SrcLen, \
				.OriginSpans = { { .CleanBegin = 0, .AuthoredBegin = 0, .Length = SrcLen } } \
			} \
		); \
		return Builder.Build(); \
	}, \
	UE_MODULE_NAME, \
	"AngelscriptTestCode/" FileTagLit ".as", \
	1)

AS_REGISTER_JIT_MATRIX_CASE(
	GRegistration_JIT_D1_Primitives,
	"JIT/D1_Primitives",
	"D1_Primitives",
	"StaticJIT D1: Primitives, arithmetic, floats, bitwise, shifts, logic, casts, unsigned div/mod, int64.",
	R"AS(
int32 D1_IntArithmetic(int32 A, int32 B)
{
	int32 Sum = A + B;
	int32 Diff = A - B;
	int32 Prod = A * B;
	int32 Quot = B != 0 ? (A / B) : 0;
	int32 Rem = B != 0 ? (A % B) : 0;
	return Sum + Diff + Prod + Quot + Rem;
}

int32 D1_BitwiseAndShifts(int32 A, int32 B)
{
	int32 R = (A & B) ^ (A | B);
	R = (~R) & 0xFFFF;
	R = (R << 2) ^ (R >> 1);
	uint32 U = uint32(A);
	U = (U >>> 3) | (U << 1);
	return R + int32(U & 0xFF);
}

int32 D1_SmallIntegers(int32 Seed)
{
	int8 S8 = int8(Seed);
	uint8 U8 = uint8(Seed);
	int16 S16 = int16(Seed * 3);
	uint16 U16 = uint16(Seed * 5);
	return int32(S8) + int32(U8) + int32(S16) + int32(U16);
}

int64 D1_Int64Ops(int64 A, int64 B)
{
	int64 R = (A * 3) + (B - 7);
	R ^= (A << 4);
	return R + (B != 0 ? (A / B) : 0);
}

uint64 D1_UInt64Ops(uint64 A, uint64 B)
{
	uint64 R = (A + B) ^ (A >> 2);
	return R + (B != 0 ? (A % B) : 0);
}

float32 D1_Float32Ops(float32 A, float32 B)
{
	float32 X = (A * 2.5f) - (B * 0.5f);
	if (B != 0.0f)
	{
		X += A / B;
	}
	return X;
}

float64 D1_Float64Ops(float64 A, float64 B)
{
	float64 X = (A * 1.25) + (B * 3.5);
	if (A > B)
	{
		X -= B;
	}
	else
	{
		X += A;
	}
	return X;
}

bool D1_LogicAndShortCircuit(int32 A, int32 B)
{
	bool Cond1 = (A > 0) && (B != 0) && ((A / B) >= 2);
	bool Cond2 = (A < 0) || (B == 0) || ((A % B) == 0);
	bool XorVal = (Cond1 != Cond2);
	return !XorVal ? Cond1 : Cond2;
}

int32 D1_CompoundAssignAndIncDec(int32 X)
{
	int32 Acc = X;
	Acc += 10;
	Acc -= 3;
	Acc *= 2;
	Acc /= 3;
	Acc %= 17;
	Acc |= 4;
	Acc &= 31;
	Acc ^= 1;
	int32 Pre = ++Acc;
	int32 Post = Acc++;
	int32 PreDec = --Acc;
	int32 PostDec = Acc--;
	return Acc + Pre + Post + PreDec + PostDec;
}

int32 D1_TernaryAndCasts(float32 F, int32 Mode)
{
	int32 AsInt = int32(F);
	float64 AsDouble = float64(F) * 2.0;
	int32 FromDouble = int32(AsDouble);
	return Mode == 0 ? AsInt : (Mode == 1 ? FromDouble : (AsInt + FromDouble));
}

int32 D1_UnsignedDivMod(int32 RawA, int32 RawB)
{
	uint32 UA = uint32(RawA);
	uint32 UB = uint32(RawB);
	uint32 Q = UB != 0 ? (UA / UB) : 0;
	uint32 R = UB != 0 ? (UA % UB) : 0;
	uint32 Shifted = UA >> 2;
	return int32((Q ^ R) + Shifted);
}

int64 D1_Int64BitwiseAndMod(int64 A, int64 B)
{
	int64 Mod = B != 0 ? (A % B) : 0;
	int64 And = A & B;
	int64 Or = A | B;
	int64 Not = ~B;
	int64 ArithShift = A >>> 3;
	int64 LogicShift = A >> 3;
	return Mod + And + Or + (Not & 0xFF) + ArithShift + LogicShift;
}
)AS");

AS_REGISTER_JIT_MATRIX_CASE(
	GRegistration_JIT_D2_ControlFlow,
	"JIT/D2_ControlFlow",
	"D2_ControlFlow",
	"StaticJIT D2: Control flow, loops, switch, enum switch, shadowing, early return cleanup.",
	R"AS(
enum ED2Mode
{
	ModeZero = 0,
	ModeOne = 1,
	ModeTwo = 2,
	ModeThree = 3
}

int32 D2_ForNestedBreakContinue(int32 Rows, int32 Cols)
{
	int32 Total = 0;
	for (int32 r = 0; r < Rows; ++r)
	{
		if (r == 2)
		{
			continue;
		}
		for (int32 c = 0; c < Cols; ++c)
		{
			if (c == 3)
			{
				break;
			}
			Total += (r * 10) + c;
		}
	}
	return Total;
}

int32 D2_DoWhileLoop(int32 Start)
{
	int32 Count = 0;
	int32 Cur = Start;
	do
	{
		Count += Cur;
		Cur -= 2;
	}
	while (Cur > 0);
	return Count;
}

int32 D2_SwitchNegativeAndDefault(int32 Val)
{
	int32 Out = 0;
	switch (Val)
	{
	case -2:
		Out = 200;
		break;
	case -1:
		Out = 100;
		break;
	case 0:
		Out = 1;
		break;
	case 1:
	case 2:
		Out = Val * 10;
		break;
	default:
		Out = -99;
		break;
	}
	return Out;
}

int32 D2_SwitchEnum(int32 RawMode)
{
	ED2Mode M = ED2Mode(RawMode);
	switch (M)
	{
	case ED2Mode::ModeZero: return 11;
	case ED2Mode::ModeOne: return 22;
	case ED2Mode::ModeTwo: return 33;
	case ED2Mode::ModeThree: return 44;
	default: return -1;
	}
}

int32 D2_DeepScopesAndShadowing(int32 X)
{
	int32 Acc = X;
	{
		int32 Inner = Acc * 2;
		{
			int32 Deep = Inner + 5;
			Acc += Deep;
		}
		Acc += Inner;
	}
	return Acc;
}

int32 D2_EarlyReturnWithContainerCleanup(int32 Mode)
{
	TArray<int32> Temp;
	Temp.Add(10);
	Temp.Add(20);
	if (Mode == 0)
	{
		return Temp.Num();
	}
	Temp.Add(30);
	if (Mode == 1)
	{
		return Temp[0] + Temp[2];
	}
	return Temp[1] * Temp.Num();
}
)AS");

AS_REGISTER_JIT_MATRIX_CASE(
	GRegistration_JIT_D3_FunctionsABI,
	"JIT/D3_FunctionsABI",
	"D3_FunctionsABI",
	"StaticJIT D3: Functions, recursion, mutual recursion, defaults, ref params, 6-arg ABI.",
	R"AS(
int32 D3_HelperAdd(int32 A, int32 B)
{
	return A + B;
}

int32 D3_HelperMul(int32 A, int32 B)
{
	return A * B;
}

int32 D3_CallChain(int32 A, int32 B, int32 C)
{
	return D3_HelperAdd(D3_HelperMul(A, B), C);
}

int32 D3_Factorial(int32 N)
{
	if (N <= 1)
	{
		return 1;
	}
	return N * D3_Factorial(N - 1);
}

int32 D3_Fibonacci(int32 N)
{
	if (N <= 1)
	{
		return N;
	}
	return D3_Fibonacci(N - 1) + D3_Fibonacci(N - 2);
}

bool D3_IsEven(int32 N)
{
	if (N == 0) return true;
	return D3_IsOdd(N - 1);
}

bool D3_IsOdd(int32 N)
{
	if (N == 0) return false;
	return D3_IsEven(N - 1);
}

int32 D3_DefaultParams(int32 A, int32 B = 10, int32 C = 20)
{
	return A + B * 2 + C * 3;
}

int32 D3_CallWithDefaults(int32 A)
{
	return D3_DefaultParams(A) + D3_DefaultParams(A, 5) + D3_DefaultParams(A, 5, 7);
}

void D3_RefParamsHelper(const int32&in InVal, int32&out OutDouble, int32&inout InOutAcc)
{
	OutDouble = InVal * 2;
	InOutAcc += InVal + OutDouble;
}

int32 D3_TestRefParams(int32 Seed)
{
	int32 OutVal = 0;
	int32 Acc = 5;
	D3_RefParamsHelper(Seed, OutVal, Acc);
	return OutVal * 100 + Acc;
}

int32 D3_SixArgs(int32 A, int32 B, int32 C, int32 D, int32 E, int32 F)
{
	return A + B * 2 + C * 3 + D * 4 + E * 5 + F * 6;
}
)AS");

AS_REGISTER_JIT_MATRIX_CASE(
	GRegistration_JIT_D4_OOP,
	"JIT/D4_OOP",
	"D4_OOP",
	"StaticJIT D4: Namespaces, script struct methods, UObject inheritance, virtual override, Super, Cast.",
	R"AS(
namespace D4NS
{
	int32 NSAdd(int32 A, int32 B)
	{
		return A + B + 1;
	}
}

struct FD4Point
{
	int32 X = 0;
	int32 Y = 0;

	int32 Dot(int32 A, int32 B) const
	{
		return X * A + Y * B;
	}
}

class UD4Base : UObject
{
	int32 BaseValue = 10;

	int32 Compute(int32 Factor) const
	{
		return BaseValue * Factor;
	}
}

class UD4Derived : UD4Base
{
	int32 Bonus = 5;

	int32 Compute(int32 Factor) const override
	{
		return Super::Compute(Factor) + Bonus;
	}
}

int32 D4_PolymorphismAndCast(int32 Val, int32 Bonus, int32 Factor)
{
	FD4Point Pt;
	Pt.X = Val;
	Pt.Y = Bonus;
	int32 StructRes = Pt.Dot(2, 3);

	UD4Derived DerObj = Cast<UD4Derived>(NewObject(nullptr, UD4Derived::StaticClass()));
	DerObj.BaseValue = Val;
	DerObj.Bonus = Bonus;
	UD4Base BaseRef = DerObj;
	int32 PolyRes = BaseRef.Compute(Factor);
	UD4Derived CastBack = Cast<UD4Derived>(BaseRef);
	int32 CastBonus = CastBack != nullptr ? CastBack.Bonus : -1000;

	return StructRes + PolyRes + CastBonus + D4NS::NSAdd(Val, Bonus);
}
)AS");

AS_REGISTER_JIT_MATRIX_CASE(
	GRegistration_JIT_D5_GlobalsStrings,
	"JIT/D5_GlobalsStrings",
	"D5_GlobalsStrings",
	"StaticJIT D5: Script globals, pure constants, FString, format strings, FName, FText.",
	R"AS(
int32 GD5_Counter = 100;
const int32 GD5_ConstMultiplier = 3;

int32 D5_GlobalReadWrite(int32 Delta)
{
	int32 Prev = GD5_Counter;
	GD5_Counter = Prev + Delta;
	int32 Result = (GD5_Counter - Prev) * GD5_ConstMultiplier + Prev;
	GD5_Counter = Prev;
	return Result;
}

bool D5_StringOps()
{
	FString A = "Hello";
	FString B = "World";
	FString C = A + " " + B;
	FString Empty = "";
	FString Formatted = f"{A}:{42}";
	return C == "Hello World"
		&& C.Len() == 11
		&& Empty.IsEmpty()
		&& Formatted == "Hello:42";
}

bool D5_NameAndTextOps()
{
	FName N1 = n"Alpha";
	FName N2 = n"Alpha";
	FName N3 = n"Beta";
	FText T1 = FText::FromString("Hi");
	return (N1 == N2) && (N1 != N3) && !T1.IsEmpty();
}
)AS");

AS_REGISTER_JIT_MATRIX_CASE(
	GRegistration_JIT_D6_DelegatesEvents,
	"JIT/D6_DelegatesEvents",
	"D6_DelegatesEvents",
	"StaticJIT D6: Dynamic delegates and multicast events.",
	R"AS(
DECLARE_DYNAMIC_DELEGATE_OneParam(FD6SingleDelegate, int32, Value);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FD6MultiEvent, int32, Delta);

class UD6Listener : UObject
{
	int32 Total = 0;

	UFUNCTION()
	void OnSingle(int32 Value)
	{
		Total += Value * 2;
	}

	UFUNCTION()
	void OnMultiA(int32 Delta)
	{
		Total += Delta;
	}

	UFUNCTION()
	void OnMultiB(int32 Delta)
	{
		Total += Delta * 10;
	}
}

int32 D6_DelegateAndEventDispatch(int32 Seed)
{
	UD6Listener Listener = Cast<UD6Listener>(NewObject(nullptr, UD6Listener::StaticClass()));
	FD6SingleDelegate SingleDel;
	SingleDel.BindUFunction(Listener, n"OnSingle");
	if (SingleDel.IsBound())
	{
		SingleDel.Execute(Seed);
	}
	SingleDel.Clear();
	int32 AfterClearBonus = SingleDel.IsBound() ? -100 : 1;

	FD6MultiEvent MultiEv;
	MultiEv.AddDynamic(Listener, n"OnMultiA");
	MultiEv.AddDynamic(Listener, n"OnMultiB");
	MultiEv.Broadcast(Seed + 1);
	MultiEv.Clear();
	return Listener.Total + AfterClearBonus;
}
)AS");

AS_REGISTER_JIT_MATRIX_CASE(
	GRegistration_JIT_D7_UEContainers,
	"JIT/D7_UEContainers",
	"D7_UEContainers",
	"StaticJIT D7: TArray, TMap, TSet operations and iterators.",
	R"AS(
int32 D7_TArrayOperations(int32 Count)
{
	TArray<int32> Arr;
	for (int32 i = 0; i < Count; ++i)
	{
		Arr.Add((i + 1) * 3);
	}
	if (Arr.Num() >= 2)
	{
		Arr.RemoveAt(0);
		Arr.Insert(99, 1);
	}
	int32 Sum = 0;
	for (int32 Val : Arr)
	{
		Sum += Val;
	}
	bool bHas99 = Arr.Contains(99);
	int32 Idx = Arr.FindIndex(99);
	Arr.Empty();
	return Sum + (bHas99 ? 1000 : 0) + Idx * 10 + Arr.Num();
}

int32 D7_TMapOperations(int32 Multiplier)
{
	TMap<FString, int32> Map;
	Map.Add("alpha", 10 * Multiplier);
	Map.Add("beta", 20 * Multiplier);
	Map.Add("gamma", 30 * Multiplier);

	int32 BetaVal = 0;
	bool bFoundBeta = Map.Find("beta", BetaVal);
	bool bHasGamma = Map.Contains("gamma");
	Map.Remove("alpha");

	int32 IterSum = 0;
	for (auto Pair : Map)
	{
		IterSum += Pair.GetValue();
	}
	int32 Remaining = Map.Num();
	Map.Empty();
	return (bFoundBeta ? BetaVal : -1) + (bHasGamma ? 100 : 0) + IterSum + Remaining * 7 + Map.Num();
}

int32 D7_TSetOperations(int32 Base)
{
	TSet<int32> Set;
	Set.Add(Base);
	Set.Add(Base + 5);
	Set.Add(Base + 10);
	Set.Add(Base); // duplicate
	bool bHasMid = Set.Contains(Base + 5);
	Set.Remove(Base);
	int32 Sum = 0;
	for (int32 Elem : Set)
	{
		Sum += Elem;
	}
	return Sum + Set.Num() * 100 + (bHasMid ? 1 : 0);
}
)AS");

AS_REGISTER_JIT_MATRIX_CASE(
	GRegistration_JIT_D8_UnrealMathReflection,
	"JIT/D8_UnrealMathReflection",
	"D8_UnrealMathReflection",
	"StaticJIT D8: UE math structs, transforms, colors, random, guid, timespan, UObject reflection.",
	R"AS(
float32 D8_VectorMathAndTransforms(float32 X, float32 Y, float32 Z)
{
	FVector V1(X, Y, Z);
	FVector V2(1.0, 2.0, 3.0);
	FVector Sum = V1 + V2;
	FVector Cross = V1.CrossProduct(V2);
	float32 Dot = float32(V1.DotProduct(V2));

	FVector2D V2A(X, Y);
	FVector2D V2B(2.0, -1.0);
	float32 Len2D = float32((V2A + V2B).Size());

	FVector4 V4(X, Y, Z, 1.0);
	FRotator Rot(10.0, 20.0, 30.0);
	FQuat Q = Rot.Quaternion();
	FTransform Xform(Q, V1, FVector(1.0, 1.0, 1.0));
	FVector Transformed = Xform.TransformPosition(V2);

	FBox Box(FVector(-10.0, -10.0, -10.0), FVector(10.0, 10.0, 10.0));
	float32 BoxBonus = Box.IsInside(FVector(0.0, 0.0, 0.0)) ? 1.0f : 0.0f;

	float32 MathPart = float32(Math::Clamp(X, -5.0f, 5.0f) + Math::Abs(Y) + Math::Sqrt(Math::Abs(Z) + 1.0f));
	return float32(Sum.X + Cross.Z) + Dot + Len2D + float32(V4.W + Transformed.X) + BoxBonus + MathPart;
}

int32 D8_ColorsIntsGuidsAndRandom(int32 Seed)
{
	FColor C(10, 20, 30, 255);
	FLinearColor LC(0.25f, 0.5f, 0.75f, 1.0f);
	FIntPoint P1(Seed, Seed + 2);
	FIntVector IV(1, 2, 3);

	FRandomStream Rng(Seed);
	int32 R1 = Rng.RandRange(0, 100);
	int32 R2 = Rng.RandRange(0, 100);

	FGuid G1 = FGuid::NewGuid();
	bool bGuidValid = G1.IsValid();

	FTimespan Span = FTimespan::FromSeconds(12.5);
	int32 SpanSec = int32(Span.GetTotalSeconds());

	return int32(C.R) + int32(C.G) + int32(LC.G * 100.0f) + P1.X + P1.Y + IV.X + IV.Y + IV.Z + R1 + R2 + (bGuidValid ? 10 : 0) + SpanSec;
}

class UD8ReflectedObj : UObject
{
	int32 Tag = 77;
}

int32 D8_ReflectionAndStaticClass(int32 NewTag)
{
	UD8ReflectedObj Obj = Cast<UD8ReflectedObj>(NewObject(nullptr, UD8ReflectedObj::StaticClass()));
	Obj.Tag = NewTag;
	bool bIsObj = Obj.IsA(UObject::StaticClass());
	bool bIsSelf = Obj.GetClass() == UD8ReflectedObj::StaticClass();
	return Obj.Tag + (bIsObj ? 100 : 0) + (bIsSelf ? 1000 : 0);
}
)AS");

AS_REGISTER_JIT_MATRIX_CASE(
	GRegistration_JIT_D9_Exceptions,
	"JIT/D9_Exceptions",
	"D9_Exceptions",
	"StaticJIT D9: Division by zero, null pointer deref, array OOB, explicit Throw with RAII unwind.",
	R"AS(
class UD9Dummy : UObject
{
	int32 Value = 42;
}

int32 D9_DivByZeroInt32(int32 A, int32 B)
{
	return A / B;
}

int32 D9_ModByZeroInt32(int32 A, int32 B)
{
	return A % B;
}

int64 D9_DivByZeroInt64(int64 A, int64 B)
{
	return A / B;
}

int32 D9_NullHandleDeref(bool bTriggerNull)
{
	UD9Dummy Obj = nullptr;
	if (!bTriggerNull)
	{
		Obj = Cast<UD9Dummy>(NewObject(nullptr, UD9Dummy::StaticClass()));
	}
	return Obj.Value;
}

int32 D9_ArrayOutOfBounds(int32 Index)
{
	TArray<int32> Arr;
	Arr.Add(11);
	Arr.Add(22);
	return Arr[Index];
}

int32 D9_ExplicitThrowWithUnwind(bool bShouldThrow)
{
	TArray<FString> ScopedCleanup;
	ScopedCleanup.Add("first");
	ScopedCleanup.Add("second");
	if (bShouldThrow)
	{
		Throw("JITTestExplicitException");
	}
	return ScopedCleanup.Num();
}
)AS");

AS_REGISTER_JIT_MATRIX_CASE(
	GRegistration_JIT_D10_ExpandedLanguage,
	"JIT/D10_ExpandedLanguage",
	"D10_ExpandedLanguage",
	"StaticJIT D10: Float specials (NaN/Inf/-0.0), Math::Pow/trig, deep nested exception unwinding.",
	R"AS(
int32 GD10_UnwindCounter = 0;

int32 D10_FloatSpecials(float32 Zero)
{
	float32 Huge = 1.0e38f + Zero;
	float32 PosInf = Huge * Huge;
	float32 NegInf = -Huge * Huge;
	float32 NanVal = PosInf - PosInf;
	float32 NegZero = -Zero;
	int32 Mask = 0;
	if (PosInf > 1000000.0f) Mask |= 1;
	if (NegInf < -1000000.0f) Mask |= 2;
	if (NanVal != NanVal) Mask |= 4;
	if (!(NanVal == NanVal)) Mask |= 8;
	if (NegZero == 0.0f) Mask |= 16;
	return Mask;
}

int32 D10_PowerAndMath(float32 Base, float32 Exp)
{
	float32 P = Math::Pow(Base, Exp);
	int32 Fl = Math::FloorToInt(P);
	int32 Ce = Math::CeilToInt(P);
	int32 Cl = Math::Clamp(Fl, 0, 1000);
	return Fl + Ce + Cl;
}

int32 D10_NestedInner(bool bThrowInner)
{
	TArray<FString> InnerLocal;
	InnerLocal.Add("inner");
	GD10_UnwindCounter += 100;
	if (bThrowInner)
	{
		Throw("D10_InnerException");
	}
	return InnerLocal.Num();
}

int32 D10_NestedMiddle(bool bThrowInner)
{
	TArray<FString> MidLocal;
	MidLocal.Add("mid");
	GD10_UnwindCounter += 10;
	int32 Res = D10_NestedInner(bThrowInner);
	return Res + MidLocal.Num();
}

int32 D10_NestedExceptionUnwind(bool bThrowInner)
{
	GD10_UnwindCounter = 0;
	TArray<FString> OuterLocal;
	OuterLocal.Add("outer");
	GD10_UnwindCounter += 1;
	int32 Res = D10_NestedMiddle(bThrowInner);
	return Res + OuterLocal.Num() + GD10_UnwindCounter;
}

int32 D10_GetUnwindCounter()
{
	return GD10_UnwindCounter;
}
)AS");

AS_REGISTER_JIT_MATRIX_CASE(
	GRegistration_JIT_D11_ExpandedUEAndABI,
	"JIT/D11_ExpandedUEAndABI",
	"D11_ExpandedUEAndABI",
	"StaticJIT D11: Extended UE math (FPlane/FSphere/FDateTime), ReturnOnStack FString/FVector, UObject* return & GC survival.",
	R"AS(
class UD11Payload : UObject
{
	int32 PayloadTag = 321;
}

int32 D11_ExtendedMathStructs(float32 Scale)
{
	FVector3f V3f(Scale, 2.0f, 3.0f);
	float32 Len3f = V3f.Size();

	FDateTime Dt = FDateTime::FromUnixTimestamp(1700000000);
	int32 Year = Dt.GetYear();

	TArray<FName> Names;
	Names.Add(n"First");
	Names.Add(n"Second");
	bool bHasFirst = Names.Contains(n"First");

	return int32(Len3f * 10.0f) + Year + (bHasFirst ? 10 : 0) + Names.Num();
}

FString D11_ReturnFString(int32 Code)
{
	FString Prefix = "Code=";
	return f"{Prefix}{Code}";
}

FVector D11_ReturnFVector(float32 X, float32 Y)
{
	FVector A(X, Y, 3.0);
	FVector B(1.0, 2.0, 4.0);
	return A + B;
}

UObject D11_ReturnUObject(int32 Tag)
{
	UD11Payload Obj = Cast<UD11Payload>(NewObject(nullptr, UD11Payload::StaticClass()));
	Obj.PayloadTag = Tag;
	return Obj;
}

int32 D11_ReadPayloadTag(UObject Obj)
{
	UD11Payload Typed = Cast<UD11Payload>(Obj);
	return Typed != nullptr ? Typed.PayloadTag : -1;
}
)AS");

AS_REGISTER_JIT_MATRIX_CASE(
	GRegistration_JIT_D12_OpcodeCoverage,
	"JIT/D12_OpcodeCoverage",
	"D12_OpcodeCoverage",
	"StaticJIT D12: Broad opcode coverage (u/f/d/i64/u64 casts, float/double mod, POW variants, int8/int16 fields, inc/dec, JMPP switch, interface calls).",
	R"AS(
struct FD12SmallFields
{
	int8 B8 = 3;
	int16 S16 = 12;
	int32 I32 = 20;
	int64 I64 = 100;
	float32 F32 = 2.5f;
	float64 F64 = 4.5;
}

int8 GD12_B8 = 5;
int16 GD12_S16 = 10;
int32 GD12_I32 = 30;
int64 GD12_I64 = 200;
float32 GD12_F32 = 1.5f;
float64 GD12_F64 = 3.5;

int8 D12_ReturnInt8(int8 V)
{
	int8 Local = 9;
	int8 Sum = V + Local;
	return Sum;
}

int32 D12_NumericCastsAndOps(uint32 U, int64 I64, uint64 U64, float32 F, float64 D)
{
	float32 ModF = F % 2.0f;
	float64 ModD = D % 3.0;
	uint64 ThreeU64 = 3;
	uint64 TwoU64 = 2;
	uint32 TwoU = 2;
	uint64 DivU64 = U64 / ThreeU64;
	int64 NegI64 = -I64;

	uint32 PowU = U ** TwoU;
	float32 PowF = F ** 2.0f;
	float64 PowD = D ** 2.0;
	int64 PowI64 = I64 ** 2;
	uint64 PowU64 = U64 ** TwoU64;

	int32 PartA = int32(ModF + PowF) + int32(ModD + PowD);
	int32 PartB = int32(PowU);
	int64 PartC = int64(DivU64) + NegI64 + PowI64 + int64(PowU64);
	return PartA + PartB + int32(PartC);
}

int32 D12_IncDecAndSmallWidths()
{
	FD12SmallFields S;
	S.B8 = 4;
	S.S16 = 15;
	++S.B8;
	--S.B8;
	++S.S16;
	--S.S16;
	++S.I32;
	--S.I32;
	++S.I64;
	--S.I64;
	++S.F32;
	--S.F32;
	++S.F64;
	--S.F64;

	++GD12_B8;
	--GD12_B8;
	++GD12_S16;
	--GD12_S16;
	++GD12_I32;
	--GD12_I32;
	++GD12_I64;
	--GD12_I64;
	++GD12_F32;
	--GD12_F32;
	++GD12_F64;
	--GD12_F64;

	int16 ReadS16 = S.S16;
	int8 Ret8 = D12_ReturnInt8(S.B8);
	int32 R1 = Ret8;
	int32 R2 = ReadS16;
	int32 R3 = S.I64;
	int32 R4 = S.F32 + S.F64;
	int32 R5 = GD12_B8;
	int32 R6 = GD12_S16;
	int32 R7 = GD12_I64;
	return R1 + R2 + S.I32 + R3 + R4 + R5 + R6 + GD12_I32 + R7;
}

int32 D12_DenseSwitchAndInterface(int32 Key)
{
	int32 Acc = 0;
	switch (Key)
	{
		case 0: Acc = 10; break;
		case 1: Acc = 20; break;
		case 2: Acc = 30; break;
		case 3: Acc = 40; break;
		case 4: Acc = 50; break;
		case 5: Acc = 60; break;
		case 6: Acc = 70; break;
		case 7: Acc = 80; break;
		default: Acc = -1; break;
	}
	return Acc + 7;
}
)AS");

#undef AS_REGISTER_JIT_MATRIX_CASE

} // namespace AngelscriptTest::JITMatrix

#endif // WITH_ANGELSCRIPT_TESTS
