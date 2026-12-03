/*
   Shared StaticJIT test suite catalog consumed by both AngelscriptJITGenTests
   and AngelscriptJITRunTests so both modules always compile and verify the exact
   same AngelscriptTestCore + 10-dimension JIT matrix scripts, provider namespaces,
   coverage report, and handoff manifest.
*/
#pragma once

#include "CoreMinimal.h"
#include "Framework/Catalog/AngelscriptTestCode.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace AngelscriptJITTestCatalog
{
	struct FCuratedTestCodeEntry
	{
		const TCHAR* SuiteId;
		const TCHAR* CaseId;
		const TCHAR* FileTag;
		const TCHAR* VersionTag;
		const TCHAR* VirtualFilename;
	};

	struct FInlineTestModuleEntry
	{
		const TCHAR* SuiteId;
		const TCHAR* CaseId;
		const TCHAR* VirtualFilename;
		const char* SourceUtf8;
	};

	inline TConstArrayView<FCuratedTestCodeEntry> GetCuratedEntries()
	{
		static const FCuratedTestCodeEntry Entries[] = {
			{ TEXT("CoreCurated"), TEXT("ControlFlow_If"), TEXT("Language/ControlFlow/If"), TEXT("if"), TEXT("JITSuite_ControlFlow_If.as") },
			{ TEXT("CoreCurated"), TEXT("ControlFlow_While"), TEXT("Language/ControlFlow/While"), TEXT("while"), TEXT("JITSuite_ControlFlow_While.as") },
			{ TEXT("CoreCurated"), TEXT("ControlFlow_Switch"), TEXT("Language/ControlFlow/Switch"), TEXT("switch-basic"), TEXT("JITSuite_ControlFlow_Switch.as") },
			{ TEXT("CoreCurated"), TEXT("TArray_Int"), TEXT("Containers/TArray/AddAndOrder"), TEXT("AddAndOrder"), TEXT("JITSuite_TArray_Int.as") },
			{ TEXT("CoreCurated"), TEXT("TArray_FVector"), TEXT("Containers/TArray/AddAndOrderFVector"), TEXT("AddAndOrderFVector"), TEXT("JITSuite_TArray_FVector.as") },
			{ TEXT("CoreCurated"), TEXT("TArray_FString"), TEXT("Containers/TArray/AddAndOrderFString"), TEXT("AddAndOrderFString"), TEXT("JITSuite_TArray_FString.as") },
		};
		return MakeArrayView(Entries);
	}

	inline TConstArrayView<FInlineTestModuleEntry> GetInlineMatrixEntries()
	{
		static const char* const D1_Primitives = R"AS(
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
)AS";

		static const char* const D2_ControlFlow = R"AS(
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
)AS";

		static const char* const D3_FunctionsABI = R"AS(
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
)AS";

		static const char* const D4_OOP = R"AS(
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
)AS";

		static const char* const D5_GlobalsStrings = R"AS(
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
)AS";

		static const char* const D6_DelegatesEvents = R"AS(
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
)AS";

		static const char* const D7_UEContainers = R"AS(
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
)AS";

		static const char* const D8_UnrealMathReflection = R"AS(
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
)AS";

		static const char* const D9_Exceptions = R"AS(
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
)AS";

		static const FInlineTestModuleEntry Entries[] = {
			{ TEXT("D1_Primitives"), TEXT("D1_PrimitivesAndOperators"), TEXT("JITSuite_D1_Primitives.as"), D1_Primitives },
			{ TEXT("D2_ControlFlow"), TEXT("D2_ControlFlowAndScopes"), TEXT("JITSuite_D2_ControlFlow.as"), D2_ControlFlow },
			{ TEXT("D3_FunctionsABI"), TEXT("D3_FunctionsAndABI"), TEXT("JITSuite_D3_FunctionsABI.as"), D3_FunctionsABI },
			{ TEXT("D4_OOP"), TEXT("D4_OOPAndPolymorphism"), TEXT("JITSuite_D4_OOP.as"), D4_OOP },
			{ TEXT("D5_GlobalsStrings"), TEXT("D5_GlobalsAndStrings"), TEXT("JITSuite_D5_GlobalsStrings.as"), D5_GlobalsStrings },
			{ TEXT("D6_DelegatesEvents"), TEXT("D6_DelegatesAndEvents"), TEXT("JITSuite_D6_DelegatesEvents.as"), D6_DelegatesEvents },
			{ TEXT("D7_UEContainers"), TEXT("D7_UEContainers"), TEXT("JITSuite_D7_UEContainers.as"), D7_UEContainers },
			{ TEXT("D8_UnrealMathReflection"), TEXT("D8_UnrealMathAndReflection"), TEXT("JITSuite_D8_UnrealMathReflection.as"), D8_UnrealMathReflection },
			{ TEXT("D9_Exceptions"), TEXT("D9_ExceptionsAndUnwinding"), TEXT("JITSuite_D9_Exceptions.as"), D9_Exceptions },
		};
		return MakeArrayView(Entries);
	}

	inline const TCHAR* GetBytecodeNamespace() { return TEXT("ASJIT_Bytecode"); }
	inline const TCHAR* GetTypedASTNamespace() { return TEXT("ASJIT_TypedAST"); }
	inline const TCHAR* GetBytecodeProviderName() { return TEXT("AngelscriptJITTests.Bytecode"); }
	inline const TCHAR* GetTypedASTProviderName() { return TEXT("AngelscriptJITTests.TypedAST"); }

	inline FString ResolvePluginTestsDir()
	{
		FString Dir = FPaths::ConvertRelativePathToFull(
			FPaths::GetPath(ANSI_TO_TCHAR(__FILE__)) / TEXT(".."));
		FPaths::NormalizeDirectoryName(Dir);
		return Dir;
	}

	inline FString ResolveGeneratedRootDir()
	{
		return ResolvePluginTestsDir() / TEXT("AngelscriptJITRunTests/Generated");
	}

	inline FString ResolveBytecodeGeneratedDir()
	{
		return ResolveGeneratedRootDir() / TEXT("Bytecode");
	}

	inline FString ResolveTypedASTGeneratedDir()
	{
		return ResolveGeneratedRootDir() / TEXT("TypedAST");
	}

	inline FString ResolveManifestPath()
	{
		return ResolveGeneratedRootDir() / TEXT("JITGenManifest.json");
	}

	inline FString ResolveCoverageReportPath()
	{
		return ResolveGeneratedRootDir() / TEXT("JITCoverageReport.json");
	}

	inline FString ResolveSharedScriptStageDir()
	{
		FString RepoRoot = FPaths::ConvertRelativePathToFull(
			ResolvePluginTestsDir() / TEXT("../../../.."));
		FPaths::NormalizeDirectoryName(RepoRoot);
		return RepoRoot / TEXT("Saved/AgentTemp/jit-tests/shared-scripts");
	}

	inline bool WriteFileIfChanged(const FString& DestPath, TConstArrayView<uint8> SourceBytes, FString& OutError)
	{
		TArray<uint8> ExistingBytes;
		const bool bMatchesExisting =
			FFileHelper::LoadFileToArray(ExistingBytes, *DestPath)
			&& ExistingBytes.Num() == SourceBytes.Num()
			&& (SourceBytes.Num() == 0 || FMemory::Memcmp(ExistingBytes.GetData(), SourceBytes.GetData(), SourceBytes.Num()) == 0);
		if (!bMatchesExisting)
		{
			if (!FFileHelper::SaveArrayToFile(SourceBytes, *DestPath))
			{
				OutError = FString::Printf(TEXT("Failed to write %s"), *DestPath);
				return false;
			}
		}
		return true;
	}

	inline bool MaterializeSharedScriptsToDisk(FString& OutScriptRoot, TArray<FString>& OutCaseIds, FString& OutError)
	{
		OutScriptRoot = ResolveSharedScriptStageDir();
		IFileManager::Get().MakeDirectory(*OutScriptRoot, true);
		OutCaseIds.Reset();

		AngelscriptTest::FAngelscriptTestCode& Catalog = AngelscriptTest::FAngelscriptTestCode::GetInstance();
		if (!Catalog.IsActivated())
		{
			Catalog.ActivateRegistrations();
		}

		TSet<FString> ActiveFilenames;
		for (const FCuratedTestCodeEntry& Entry : GetCuratedEntries())
		{
			const AngelscriptTest::FAngelscriptTestSourceResult Result = Catalog.Get(Entry.FileTag, Entry.VersionTag);
			if (!Result.IsSuccess() || Result.GetCase() == nullptr)
			{
				OutError = FString::Printf(TEXT("Missing AngelscriptTestCore entry %s::%s"), Entry.FileTag, Entry.VersionTag);
				return false;
			}
			const AngelscriptTest::FAngelscriptTestSource Source = Result.GetCase()->GetSource();
			const FString DestPath = OutScriptRoot / Entry.VirtualFilename;
			if (!WriteFileIfChanged(DestPath, Source.GetBytes(), OutError))
			{
				return false;
			}
			ActiveFilenames.Add(Entry.VirtualFilename);
			OutCaseIds.Add(Entry.CaseId);
		}

		for (const FInlineTestModuleEntry& Entry : GetInlineMatrixEntries())
		{
			const int32 Len = static_cast<int32>(FCStringAnsi::Strlen(Entry.SourceUtf8));
			const TConstArrayView<uint8> Bytes(reinterpret_cast<const uint8*>(Entry.SourceUtf8), Len);
			const FString DestPath = OutScriptRoot / Entry.VirtualFilename;
			if (!WriteFileIfChanged(DestPath, Bytes, OutError))
			{
				return false;
			}
			ActiveFilenames.Add(Entry.VirtualFilename);
			OutCaseIds.Add(Entry.CaseId);
		}

		// Clean any stale .as files left from previous catalog revisions
		TArray<FString> ExistingFiles;
		IFileManager::Get().FindFiles(ExistingFiles, *(OutScriptRoot / TEXT("*.as")), true, false);
		for (const FString& File : ExistingFiles)
		{
			if (!ActiveFilenames.Contains(File))
			{
				IFileManager::Get().Delete(*(OutScriptRoot / File), false, true, true);
			}
		}
		return true;
	}
}
