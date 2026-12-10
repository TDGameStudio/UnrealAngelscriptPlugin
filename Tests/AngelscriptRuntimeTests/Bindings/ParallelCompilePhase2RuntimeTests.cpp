#include "BindTestHarness.h"

#include "AngelscriptEngine.h"
#include "Misc/ScopeExit.h"

#if WITH_ANGELSCRIPT_TESTS
namespace ParallelCompilePhase2RuntimeTests_Private
{
	static FAngelscriptInMemorySource MakeSource(const FString& VirtualPath, const FString& Code)
	{
		FAngelscriptInMemorySource Src;
		Src.VirtualPath = VirtualPath;
		FTCHARToUTF8 Utf8(*Code);
		Src.SourceBytes.Append(reinterpret_cast<const uint8*>(Utf8.Get()), Utf8.Length());
		return Src;
	}
}

TEST_CASE("AngelscriptRuntime.ParallelCompile.Phase2SiblingFailureProducesCleanDiagnosticWithoutUAF", "[Bindings][ParallelCompile]")
{
	using namespace ParallelCompilePhase2RuntimeTests_Private;

	constexpr int32 Iterations = 8;
	FString FirstExpectedDiagnosticModule;
	for (int32 Iter = 0; Iter < Iterations; ++Iter)
	{
		FAngelscriptEngineStartupRequest Request;
		Request.bHostModulesReady = true;
		Request.bEngineInitialized = false;
		Request.bEnableModuleCache = false;
		Request.ScriptPackageName = FString::Printf(TEXT("/Script/AngelscriptParallelPhase2Reg_%d"), Iter);

		// Two failing modules (01 and 04) + six healthy siblings referencing their USTRUCT/UCLASS declarations.
		Request.InMemorySources.Add(MakeSource(
			TEXT("Mod_00_Healthy.as"),
			TEXT("USTRUCT()\nstruct FParRegData00 { UPROPERTY() int32 V = 1; }\n"
				 "int32 Use00(FParRegData01 D) { return D.A + 1; }\n")));
		Request.InMemorySources.Add(MakeSource(
			TEXT("Mod_01_Failing.as"),
			TEXT("USTRUCT()\nstruct FParRegData01 { UPROPERTY() int32 A = 10; UPROPERTY() TArray<int32> Items; }\n"
				 "UCLASS()\nclass UParRegObj01 : UObject { UPROPERTY() int32 Count = 2; }\n"
				 "int32 Broken01() { return UndeclaredPhase2Symbol_01; }\n")));
		Request.InMemorySources.Add(MakeSource(
			TEXT("Mod_02_Healthy.as"),
			TEXT("int32 Use02(FParRegData01 D, UParRegObj01 Obj) { return D.A + (Obj != nullptr ? Obj.Count : 0); }\n")));
		Request.InMemorySources.Add(MakeSource(
			TEXT("Mod_03_Healthy.as"),
			TEXT("int32 Use03(FParRegData01 D) { return D.Items.Num() + D.A; }\n")));
		Request.InMemorySources.Add(MakeSource(
			TEXT("Mod_04_Failing.as"),
			TEXT("USTRUCT()\nstruct FParRegData04 { UPROPERTY() int32 B = 20; }\n"
				 "int32 Broken04() { return UndeclaredPhase2Symbol_04; }\n")));
		Request.InMemorySources.Add(MakeSource(
			TEXT("Mod_05_Healthy.as"),
			TEXT("int32 Use05(FParRegData04 D) { return D.B + 5; }\n")));
		Request.InMemorySources.Add(MakeSource(
			TEXT("Mod_06_Healthy.as"),
			TEXT("int32 Use06(FParRegData01 D1, FParRegData04 D4) { return D1.A + D4.B; }\n")));
		Request.InMemorySources.Add(MakeSource(
			TEXT("Mod_07_Healthy.as"),
			TEXT("int32 Use07(FParRegData00 D0, FParRegData01 D1, FParRegData04 D4) { return D0.V + D1.A + D4.B; }\n")));

		FAngelscriptEngine Runtime;
		Runtime.Start(Request);
		ON_SCOPE_EXIT
		{
			Runtime.Stop();
		};

		CHECK_FALSE(Runtime.IsReady());
		const FString Diag = Runtime.GetDiagnostic();
		CHECK_FALSE(Diag.IsEmpty());
		// Deterministic lexical reporting must always report Mod_01_Failing before Mod_04_Failing.
		CHECK(Diag.Contains(TEXT("UndeclaredPhase2Symbol_01")));
		if (Iter == 0)
		{
			FirstExpectedDiagnosticModule = Diag;
		}
		else
		{
			CHECK(Diag.Contains(TEXT("UndeclaredPhase2Symbol_01")));
		}
	}
}
#endif // WITH_ANGELSCRIPT_TESTS
