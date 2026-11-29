#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "Templates/Function.h"
#include "Math/RandomStream.h"
#include <type_traits>

#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
namespace AngelscriptBoundValueTest
{
}
struct FBindFixture_RuntimeColorRandomCoverageTests_ColorRandomCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    class FScopedAngelscriptModule
    {
        FRuntimeLiteralFixture Runtime;
        asIScriptModule* Module = nullptr;
    public:
        FScopedAngelscriptModule(FAutomationTestBase& Test, const TCHAR* Name, const FString& Source) : Runtime(Test)
        {
            FCompileObservation Observation;
            const bool Ready = Runtime.Compile(FName(Name), FString(Name)+TEXT(".as"), Source, Observation);
            if (!Test.TestTrue(TEXT("Original geometric value module should compile"), Ready)) return;
            Module = Runtime.CompiledOwner->GetScriptEngine()->GetModule(TCHAR_TO_UTF8(Name));
            Test.TestNotNull(TEXT("Find the published original input module"), Module);
        }
        asIScriptModule* Get() const { return Module; }
        bool IsValid() const { return Module != nullptr; }
        asIScriptModule& GetModule() const { check(Module); return *Module; }
    };

    static bool ExecuteAndExpectInt(FAutomationTestBase& Test, asIScriptModule& Module,
        const TCHAR* Declaration, const TCHAR* Label, int32 Expected)
    {
        Test.AddInfo(Label);
        AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(Test, Module, Declaration);
        return Invoke.IsValid() && Test.TestEqual(Label, Invoke.CallAndReturn<int32>(INDEX_NONE), Expected);
    }
    static bool CompileAndExpectFailure(FAutomationTestBase& Test,
        const TCHAR* ModuleName, const FString& Source, const TCHAR* Label,
        TArrayView<const FString> ExpectedDiagnosticFragments)
    {
        FRuntimeLiteralFixture Runtime(Test);
        Test.AddInfo(Label);
        FCompileObservation Observation;
        const bool bCompiled = Runtime.Compile(FName(ModuleName), FString(ModuleName) + TEXT(".as"), Source, Observation);
        bool bPassed = Test.TestFalse(*FString::Printf(TEXT("%s should fail to compile as an explicit binding boundary"), Label), bCompiled);
        bPassed &= Test.TestEqual(*FString::Printf(TEXT("%s compile result should be Error"), Label), Observation.CompileResult, ECompileResult::Error);
        bPassed &= Test.TestEqual(TEXT("Rejected source must publish no compiled module"), Observation.CompiledModuleCount, 0);
        bPassed &= Test.TestTrue(TEXT("The actual source must reach the new preprocessor"), Observation.bUsedPreprocessor);
        for (const FString& ExpectedFragment : ExpectedDiagnosticFragments)
        {
            const bool bFound = Observation.Diagnostics.ContainsByPredicate([&](const FCompileDiagnosticObservation& Diagnostic)
            {
                return Diagnostic.bIsError && Diagnostic.Message.Contains(ExpectedFragment);
            });
            bPassed &= Test.TestTrue(*FString::Printf(TEXT("%s diagnostics should contain '%s'"), Label, *ExpectedFragment), bFound);
        }
        if (Runtime.CompiledOwner)
        {
            bPassed &= Test.TestFalse(TEXT("Rejected source must leave the new Runtime unready"), Runtime.CompiledOwner->IsReady());
            bPassed &= Test.TestEqual(TEXT("Rejected source releases its owned SDK"),
                Runtime.CompiledOwner->GetNativeEngineReleaseCount(), Runtime.CompiledOwner->GetNativeEngineCreateCount());
        }
        Runtime.StopCompiled();
        return bPassed;
    }

	// Helper
	template <typename T>
	void ExpectGlobalReturn(asIScriptModule* Module, const TCHAR* Declaration, const T& Expected, const TCHAR* Message)
	{
		ASSERT_THAT(IsNotNull(Module, TEXT("math geometric module should compile before executing global function")));
		if (Module == nullptr)
		{
			return;
		}

		AngelscriptBoundValueTest::FBoundValueVmInvoker Invoker(*TestRunner, *Module, Declaration);
		ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("math geometric global function should resolve and prepare")));
		if (!Invoker.IsValid())
		{
			return;
		}
		T Result{};
		if constexpr (std::is_same_v<T, float>)
		{
			// AS `float` is double-backed on this fork (asEP_FLOAT_IS_FLOAT64=1):
			// read the return register as double before narrowing to float.
			Result = static_cast<float>(Invoker.CallAndReturn<double>(0.0));
		}
		else if constexpr (std::is_same_v<T, bool>
			|| std::is_same_v<T, int32>
			|| std::is_same_v<T, uint32>
			|| std::is_same_v<T, double>)
		{
			Result = Invoker.CallAndReturn<T>(T{});
		}
		else
		{
			ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
		}
		if constexpr (std::is_floating_point_v<T>)
		{
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Expected, Result, static_cast<T>(0.001)), Message));
		}
		else
		{
			ASSERT_THAT(AreEqual(Expected, Result, Message));
		}
	}

	template <typename T>
	void ExpectGlobalStructSatisfies(asIScriptModule* Module, const TCHAR* Declaration, TFunctionRef<bool(const T&)> Predicate, const TCHAR* Message)
	{
		ASSERT_THAT(IsNotNull(Module, TEXT("math geometric module should compile before extracting struct")));
		if (Module == nullptr)
		{
			return;
		}

		AngelscriptBoundValueTest::FBoundValueVmInvoker Invoker(*TestRunner, *Module, Declaration);
		ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("math geometric struct function should resolve and prepare")));
		if (!Invoker.IsValid())
		{
			return;
		}

		T Result{};
		ASSERT_THAT(IsTrue(Invoker.ExecuteAndExtractStruct(Result)));
		ASSERT_THAT(IsTrue(Predicate(Result), Message));
	}

	// -------------------------------------------------------------------------
	// FTransform construction patterns
	// -------------------------------------------------------------------------
	void ColorAndRandomStreamStructExpressions()
	{

		const int32 ExpectedInitialSeed = 12345;
		FRandomStream NativeStream(ExpectedInitialSeed);
		const int32 ExpectedFirstRange = NativeStream.RandRange(10, 20);
		const double ExpectedDoubleRange = NativeStream.FRandRange(1.0, 2.0);
		const uint32 ExpectedUnsigned = NativeStream.GetUnsignedInt();

		FScopedAngelscriptModule ScopedModule(*TestRunner, TEXT("ASCovMathGeom_ColorRandomStream"), TEXT(R"AS(
		FColor TestFColorConstruction()
		{
			return FColor(10, 20, 30, 40);
		}

		FColor TestFColorConstantsAndHex()
		{
			return FColor::FromHex(FColor::Red.ToHex());
		}

		FLinearColor TestFColorReinterpretAsLinear()
		{
			return FColor(128, 64, 32, 255).ReinterpretAsLinear();
		}

		FColor TestFLinearColorToFColor()
		{
			return FLinearColor(1.0, 0.5, 0.0, 1.0).ToFColor(false);
		}

		bool TestFColorInitFromStringAndAddAssign()
		{
			FColor Color;
			bool bInitialized = Color.InitFromString("(R=10,G=20,B=30,A=40)");
			Color += FColor(1, 2, 3, 4);
			return bInitialized
				&& Color == FColor(11, 22, 33, 44)
				&& FColor::White == FColor(255, 255, 255, 255)
				&& FColor::Transparent == FColor(0, 0, 0, 0);
		}

		int TestRandomStreamIntRange()
		{
			FRandomStream Stream(12345);
			return Stream.RandRange(10, 20);
		}

		double TestRandomStreamDoubleRange()
		{
			FRandomStream Stream(12345);
			Stream.RandRange(10, 20);
			return Stream.RandRange(1.0, 2.0);
		}

		uint TestRandomStreamUnsigned()
		{
			FRandomStream Stream(12345);
			Stream.RandRange(10, 20);
			Stream.RandRange(1.0, 2.0);
			return Stream.GetUnsignedInt();
		}

		bool TestRandomStreamResetAndSeed()
		{
			FRandomStream Stream(12345);
			int First = Stream.RandRange(10, 20);
			Stream.RandRange(1.0, 2.0);
			Stream.Reset();
			int ResetFirst = Stream.RandRange(10, 20);
			return Stream.GetInitialSeed() == 12345
				&& First == ResetFirst;
		}

		bool TestRandomStreamVectors()
		{
			FRandomStream Stream(12345);
			FVector Unit = Stream.GetUnitVector();
			FVector Random = Stream.VRand();
			FVector Cone = Stream.VRandCone(FVector(1, 0, 0), 0.25f);
			return Unit.IsUnit(0.001)
				&& Random.IsUnit(0.001)
				&& Cone.IsUnit(0.001)
				&& Cone.X > 0.9;
		}
		)AS"));
		asIScriptModule* Module = ScopedModule.Get();

		ExpectGlobalReturn<FColor>(Module, TEXT("FColor TestFColorConstruction()"), FColor(10, 20, 30, 40), TEXT("FColor constructor should set packed color channels"));
		ExpectGlobalReturn<FColor>(Module, TEXT("FColor TestFColorConstantsAndHex()"), FColor::Red, TEXT("FColor constants and FromHex/ToHex should round-trip"));
		ExpectGlobalStructSatisfies<FLinearColor>(Module,
			TEXT("FLinearColor TestFColorReinterpretAsLinear()"),
			[](const FLinearColor& Result)
			{
				return FMath::IsNearlyEqual(Result.R, 128.0f / 255.0f, 0.001f)
					&& FMath::IsNearlyEqual(Result.G, 64.0f / 255.0f, 0.001f)
					&& FMath::IsNearlyEqual(Result.B, 32.0f / 255.0f, 0.001f)
					&& FMath::IsNearlyEqual(Result.A, 1.0f, 0.001f);
			},
			TEXT("FColor.ReinterpretAsLinear should expose linear channel values"));
		ExpectGlobalReturn<FColor>(Module, TEXT("FColor TestFLinearColorToFColor()"), FColor(255, 128, 0, 255), TEXT("FLinearColor.ToFColor(false) should produce deterministic channel values"));
		ExpectGlobalReturn<bool>(Module, TEXT("bool TestFColorInitFromStringAndAddAssign()"), true, TEXT("FColor InitFromString/add/constant checks"));
		ExpectGlobalReturn<int32>(Module, TEXT("int TestRandomStreamIntRange()"), ExpectedFirstRange, TEXT("FRandomStream int RandRange should match native deterministic sequence"));
		ExpectGlobalReturn<double>(Module, TEXT("double TestRandomStreamDoubleRange()"), ExpectedDoubleRange, TEXT("FRandomStream double RandRange should match native deterministic sequence"));
		ExpectGlobalReturn<uint32>(Module, TEXT("uint TestRandomStreamUnsigned()"), ExpectedUnsigned, TEXT("FRandomStream GetUnsignedInt should match native deterministic sequence"));
		ExpectGlobalReturn<bool>(Module, TEXT("bool TestRandomStreamResetAndSeed()"), true, TEXT("FRandomStream Reset and GetInitialSeed"));
		ExpectGlobalReturn<bool>(Module, TEXT("bool TestRandomStreamVectors()"), true, TEXT("FRandomStream vector helpers should return unit vectors"));
	}
};

TEST_CASE("AngelscriptBind.Bindings.ColorRandomCoverage.ColorAndRandomStreamStructExpressions", "[Bindings][ColorRandomCoverage]")
{
	FBindFixture_RuntimeColorRandomCoverageTests_ColorRandomCoverage_0 FixtureInstance;
	FixtureInstance.ColorAndRandomStreamStructExpressions();
}

#endif
