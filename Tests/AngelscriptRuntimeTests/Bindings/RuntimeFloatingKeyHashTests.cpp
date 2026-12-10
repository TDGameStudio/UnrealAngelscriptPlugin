#include "BindTestHarness.h"
#include "RuntimeBoundValueTestInvokers.h"

#if WITH_ANGELSCRIPT_TESTS

using namespace AngelscriptPreprocessorTestUtils;

struct FBindFixture_RuntimeFloatingKeyHashTests_FloatingKeyHash_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	void ExpectFloatingKeys(const TCHAR* Spelling)
	{
		FString Source = TEXT(R"AS(
			int Run()
			{
				$Key First = $Key(1.25);
				$Key Duplicate = First;
				$Key Second = $Key(-3.5);
				TMap<$Key, int> Values;
				TSet<$Key> Keys;
				Values.Add(First, 10);
				Values.Add(Duplicate, 20);
				Values.Add(Second, 30);
				Keys.Add(First);
				Keys.Add(Duplicate);
				Keys.Add(Second);
				int Found = 0;
				if (!Values.Find(Duplicate, Found) || Found != 20) return -1;
				if (Values.Num() != 2 || Keys.Num() != 2) return -2;
				if (!Values.Contains(Second) || !Keys.Contains(Duplicate)) return -3;
				if (!Values.Remove(Duplicate) || Values.Contains(First) || Values.Num() != 1) return -4;
				if (!Keys.Remove(Duplicate) || Keys.Contains(First) || Keys.Num() != 1) return -5;
				return Values[Second] + Keys.Num();
			}
		)AS");
		Source.ReplaceInline(TEXT("$Key"), Spelling);
		const FString ModuleName = FString(TEXT("ASFloatingContainerKeys_")) + Spelling;
		FRuntimeLiteralFixture Runtime(*TestRunner);
		FCompileObservation Observation;
		const bool bCompiled = Runtime.Compile(FName(*ModuleName), ModuleName + TEXT(".as"), Source, Observation);
		ASSERT_THAT(IsTrue(bCompiled));
		if (!bCompiled) return;
		asIScriptModule* Module = Runtime.CompiledOwner->GetScriptEngine()->GetModule(TCHAR_TO_UTF8(*ModuleName));
		ASSERT_THAT(IsNotNull(Module));
		if (!Module) return;
		AngelscriptBoundValueTest::FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("int Run()"));
		ASSERT_THAT(AreEqual(31, Invoker.CallAndReturn<int32>(-99),
			TEXT("Floating keys must support map overwrite, lookup, removal and set deduplication")));
	}

	void Float32KeysSupportMapAndSetOperations() { ExpectFloatingKeys(TEXT("float32")); }
	void Float64KeysSupportMapAndSetOperations() { ExpectFloatingKeys(TEXT("float64")); }
	void ConfiguredFloatKeysSupportMapAndSetOperations() { ExpectFloatingKeys(TEXT("float")); }
};

TEST_CASE("AngelscriptBind.Bindings.FloatingKeyHash.Float32KeysSupportMapAndSetOperations", "[Bindings][FloatingKeyHash]")
{
	FBindFixture_RuntimeFloatingKeyHashTests_FloatingKeyHash_0 FixtureInstance;
	FixtureInstance.Float32KeysSupportMapAndSetOperations();
}
TEST_CASE("AngelscriptBind.Bindings.FloatingKeyHash.Float64KeysSupportMapAndSetOperations", "[Bindings][FloatingKeyHash]")
{
	FBindFixture_RuntimeFloatingKeyHashTests_FloatingKeyHash_0 FixtureInstance;
	FixtureInstance.Float64KeysSupportMapAndSetOperations();
}
TEST_CASE("AngelscriptBind.Bindings.FloatingKeyHash.ConfiguredFloatKeysSupportMapAndSetOperations", "[Bindings][FloatingKeyHash]")
{
	FBindFixture_RuntimeFloatingKeyHashTests_FloatingKeyHash_0 FixtureInstance;
	FixtureInstance.ConfiguredFloatKeysSupportMapAndSetOperations();
}


#endif
