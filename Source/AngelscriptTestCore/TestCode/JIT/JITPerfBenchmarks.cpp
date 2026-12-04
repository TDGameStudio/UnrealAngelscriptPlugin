#include "CoreMinimal.h"

#if WITH_ANGELSCRIPT_TESTS

#include "Framework/Catalog/AngelscriptTestCode.h"

namespace AngelscriptTest::JITPerf
{

ANGELSCRIPTTESTCORE_API void ForceLinkJITPerfBenchmarks()
{
	// Linker anchor referenced by JITTestSuiteCatalog.h so static registrations below are always linked.
}

#define AS_REGISTER_JIT_PERF_CASE(VarName, FileTagStr, VersionTagStr, SummaryStr, CodeLiteral) \
	static FAngelscriptTestCodeRegistration VarName( \
		{ \
			.Version = TEXT("v1"), \
			.Tag = TEXT(FileTagStr), \
			.Summary = TEXT(SummaryStr), \
			.Topics = { TEXT("JITPerf") } \
		}, \
		+[](const FAngelscriptTestFileMeta& FileMeta) \
		{ \
			FAngelscriptTestCodeBuilder Builder(FileMeta); \
			Builder.AddVersion( \
				{ \
					.Tag = TEXT(VersionTagStr), \
					.Summary = TEXT(SummaryStr), \
					.Topics = { TEXT("JITPerf") } \
				}, \
				AS_TEST_SOURCE(CodeLiteral)); \
			return Builder.Build(); \
		});

AS_REGISTER_JIT_PERF_CASE(
	GRegistration_JITPerf_ScalarLoop,
	"JITPerf/ScalarLoop",
	"ScalarLoop",
	"Benchmark 1: Tight integer/float scalar loop with branching.",
	R"AS(
int32 Perf_ScalarLoop(int32 N)
{
	int32 Acc = 17;
	float64 FAcc = 1.25;
	for (int32 i = 1; i <= N; ++i)
	{
		if ((i & 3) == 0)
		{
			Acc += (i * 3) ^ (Acc >> 2);
		}
		else
		{
			Acc -= (i + 7);
		}
		FAcc += float64(i & 15) * 0.125;
	}
	return Acc + int32(FAcc);
}
)AS");

AS_REGISTER_JIT_PERF_CASE(
	GRegistration_JITPerf_RecursionCall,
	"JITPerf/RecursionCall",
	"RecursionCall",
	"Benchmark 2: Recursive Fibonacci stressing function call overhead.",
	R"AS(
int32 Perf_Fib(int32 N)
{
	if (N <= 1)
	{
		return N;
	}
	return Perf_Fib(N - 1) + Perf_Fib(N - 2);
}
)AS");

AS_REGISTER_JIT_PERF_CASE(
	GRegistration_JITPerf_UnrealMath,
	"JITPerf/UnrealMath",
	"UnrealMath",
	"Benchmark 3: High-frequency FVector arithmetic, DotProduct, CrossProduct, and Size.",
	R"AS(
float64 Perf_VectorMath(int32 N)
{
	FVector A(1.0, 2.0, 3.0);
	FVector B(0.5, -1.25, 2.5);
	float64 Total = 0.0;
	for (int32 i = 0; i < N; ++i)
	{
		FVector Sum = A + B;
		FVector Diff = A - B;
		float64 Dot = Sum.DotProduct(Diff);
		FVector Cross = A.CrossProduct(B);
		Total += Dot + Cross.SizeSquared();
		A.X = A.X + 0.001;
		B.Y = B.Y - 0.0005;
	}
	return Total;
}
)AS");

AS_REGISTER_JIT_PERF_CASE(
	GRegistration_JITPerf_Containers,
	"JITPerf/Containers",
	"Containers",
	"Benchmark 4: TArray<int32> Reserve/Add/Index + TMap<int32,int32> Contains/Num.",
	R"AS(
int32 Perf_ArrayAndMap(int32 N)
{
	TArray<int32> Arr;
	Arr.Reserve(N);
	for (int32 i = 0; i < N; ++i)
	{
		Arr.Add((i * 7 + 3) & 1023);
	}
	int32 Sum = 0;
	for (int32 i = 0; i < Arr.Num(); ++i)
	{
		Sum += Arr[i];
	}
	TMap<int32, int32> Map;
	int32 MapLimit = N / 4;
	for (int32 i = 0; i < MapLimit; ++i)
	{
		Map.Add(i, i * 3);
	}
	int32 Hits = 0;
	for (int32 i = 0; i < MapLimit; ++i)
	{
		if (Map.Contains(i))
		{
			++Hits;
		}
	}
	return Sum + Hits + Map.Num();
}
)AS");

AS_REGISTER_JIT_PERF_CASE(
	GRegistration_JITPerf_StringOps,
	"JITPerf/StringOps",
	"StringOps",
	"Benchmark 5: FString concatenation, Len, ToUpper, and equality checks.",
	R"AS(
int32 Perf_StringOps(int32 N)
{
	FString Base = "alpha";
	FString Suffix = "_beta";
	int32 TotalLen = 0;
	for (int32 i = 0; i < N; ++i)
	{
		FString Combined = Base + Suffix;
		FString Upper = Combined.ToUpper();
		TotalLen += Upper.Len();
		if (Combined == "alpha_beta")
		{
			TotalLen += 1;
		}
	}
	return TotalLen;
}
)AS");

#undef AS_REGISTER_JIT_PERF_CASE

} // namespace AngelscriptTest::JITPerf

#endif // WITH_ANGELSCRIPT_TESTS
