#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"

#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;

struct FBindFixture_RuntimeTimerBoundariesCoverageTests_TimerBoundariesCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    static bool CompileAndExpectFailure(FAutomationTestBase& Test, FRuntimeLiteralFixture& Runtime,
        const TCHAR* ModuleName, const FString& Source, const TCHAR* Label,
        TArrayView<const FString> ExpectedDiagnosticFragments)
    {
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

	void TimerWithParameters()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		const FString ScriptSource = TEXT(R"AS(
			UCLASS()
			class ACoverageTimerWithParametersActor : AActor
			{
				FTimerHandle ParameterHandle;

				UFUNCTION()
				void ParameterCallback(int Value, FString Message)
				{
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					ParameterHandle = UKismetSystemLibrary::SetTimer(this, "ParameterCallback", 0.1f, false, 42, "payload");
				}
			}
			)AS");
		const TArray<FString> ExpectedDiagnostics = { TEXT("SetTimer") };
		ASSERT_THAT(IsTrue(CompileAndExpectFailure(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageTimer_WithParametersUnsupported"),
			*ScriptSource,
			TEXT("UKismetSystemLibrary::SetTimer by function name should reject callbacks that require parameters"),
			MakeArrayView(ExpectedDiagnostics))));
	}

	void TimerDelegateLambdaSetTimerBoundary()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		const FString ScriptSource = TEXT(R"AS(
			UCLASS()
			class ACoverageTimerDelegateLambdaActor : AActor
			{
				UPROPERTY()
				int LambdaCapturedValue = 0;

				FTimerHandle LambdaHandle;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					int CapturedValue = 42;
					LambdaHandle = UKismetSystemLibrary::SetTimer(FTimerDelegate(this, function()
					{
						LambdaCapturedValue = CapturedValue;
					}), 0.1f, false);
				}
			}
			)AS");
		const TArray<FString> ExpectedDiagnostics = { TEXT("FTimerDelegate") };
		ASSERT_THAT(IsTrue(CompileAndExpectFailure(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageTimer_DelegateLambdaUnsupported"),
			*ScriptSource,
			TEXT("UKismetSystemLibrary::SetTimer currently exposes function-name timers, not FTimerDelegate lambda overloads"),
			MakeArrayView(ExpectedDiagnostics))));
	}

	void TimerFirstDelay()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		const FString ScriptSource = TEXT(R"AS(
			UCLASS()
			class ACoverageTimerFirstDelayActor : AActor
			{
				FTimerHandle FirstDelayHandle;

				UFUNCTION()
				void FirstDelayCallback()
				{
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					FirstDelayHandle = UKismetSystemLibrary::SetTimer(this, "FirstDelayCallback", 1.0f, true, 2.0f);
				}
			}
			)AS");
		const TArray<FString> ExpectedDiagnostics = { TEXT("SetTimer") };
		ASSERT_THAT(IsTrue(CompileAndExpectFailure(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageTimer_FirstDelayUnsupported"),
			*ScriptSource,
			TEXT("UKismetSystemLibrary::SetTimer should reject passing float as the bMaxOncePerFrame bool parameter"),
			MakeArrayView(ExpectedDiagnostics))));
	}

	void SystemDelay()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		// UKismetSystemLibrary::Delay is a latent UFUNCTION whose bound signature requires an
		// FLatentActionInfo argument: void Delay(float32 Duration, FLatentActionInfo LatentInfo).
		// AngelScript on this fork has no latent-action infrastructure to synthesize that info,
		// so calling Delay with only a duration cannot resolve. Captured as a compile boundary
		// instead of a positive latent-execution expectation.
		const FString ScriptSource = TEXT(R"AS(
			UCLASS()
			class ACoverageTimerSystemDelayActor : AActor
			{
				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					UKismetSystemLibrary::Delay(0.5f);
				}
			}
			)AS");
		const TArray<FString> ExpectedDiagnostics = { TEXT("Delay") };
		ASSERT_THAT(IsTrue(CompileAndExpectFailure(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageTimer_SystemDelay"),
			*ScriptSource,
			TEXT("UKismetSystemLibrary::Delay is latent and requires FLatentActionInfo; it cannot be called with only a duration"),
			MakeArrayView(ExpectedDiagnostics))));
	}

	void TimerLambdaCapture()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		const FString ScriptSource = TEXT(R"AS(
			UCLASS()
			class ACoverageTimerLambdaCaptureActor : AActor
			{
				FTimerHandle LambdaHandle1;
				FTimerHandle LambdaHandle2;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Print("TimerLambdaCapture: Testing lambda callbacks with captured variables");

					int LocalValue = 42;
					FString LocalMessage = "Hello from lambda";

					// Lambda timer with captured variables
					UKismetSystemLibrary::SetTimer(FTimerDelegate(this, function()
					{
						Print("Lambda timer callback executed");
						Print("Captured LocalValue: " + LocalValue);
						Print("Captured LocalMessage: " + LocalMessage);
					}), 0.1f, false);

					// Multiple lambda timers with different captured values
					int Value1 = 100;
					int Value2 = 200;

					LambdaHandle1 = UKismetSystemLibrary::SetTimer(FTimerDelegate(this, function()
					{
						Print("Lambda1 with captured value: " + Value1);
					}), 0.2f, false);

					LambdaHandle2 = UKismetSystemLibrary::SetTimer(FTimerDelegate(this, function()
					{
						Print("Lambda2 with captured value: " + Value2);
					}), 0.3f, false);
				}
			}
			)AS");
		const TArray<FString> ExpectedDiagnostics = { TEXT("FTimerDelegate") };
		ASSERT_THAT(IsTrue(CompileAndExpectFailure(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageTimer_LambdaCaptureUnsupported"),
			*ScriptSource,
			TEXT("captured lambda timer delegates should remain an explicit unsupported UKismetSystemLibrary::SetTimer boundary"),
			MakeArrayView(ExpectedDiagnostics))));
	}

	void TimerDelegateLambdaSingleShotBoundary()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		const FString ScriptSource = TEXT(R"AS(
			UCLASS()
			class ACoverageTimerDelegateLambdaActor : AActor
			{
				UPROPERTY()
				int LambdaCallCount = 0;

				UPROPERTY()
				int LambdaObservedValue = 0;

				UPROPERTY()
				bool bLambdaHandleActiveAfterSet = false;

				UPROPERTY()
				int SeedValue = 41;

				FTimerHandle LambdaHandle;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					LambdaHandle = UKismetSystemLibrary::SetTimer(FTimerDelegate(this, function()
					{
						LambdaCallCount++;
						LambdaObservedValue = SeedValue + 1;
					}), 0.05f, false);

					bLambdaHandleActiveAfterSet = UKismetSystemLibrary::IsTimerActiveHandle(LambdaHandle);
				}
			}
			)AS");
		const TArray<FString> ExpectedDiagnostics = { TEXT("FTimerDelegate") };
		ASSERT_THAT(IsTrue(CompileAndExpectFailure(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageTimer_DelegateLambdaSingleShotUnsupported"),
			*ScriptSource,
			TEXT("single-shot FTimerDelegate lambda timers should remain unsupported until the delegate overload is bound"),
			MakeArrayView(ExpectedDiagnostics))));
	}

	void LatentMovementFunctionsRemainCompileBoundaries()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		const FString ScriptSource = TEXT(R"AS(
			UCLASS()
			class ACoverageTimerLatentMovementBoundaryActor : AActor
			{
				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					MoveComponentTo(nullptr, FVector::ZeroVector, FRotator::ZeroRotator, false, false, 0.25f, false, EMoveComponentAction::Move);
					RotatorTo(FRotator::ZeroRotator, FRotator(0.0f, 90.0f, 0.0f), 0.25f, 0.0f);
				}
			}
			)AS");
		const TArray<FString> ExpectedDiagnostics = { TEXT("MoveComponentTo"), TEXT("RotatorTo") };
		ASSERT_THAT(IsTrue(CompileAndExpectFailure(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageTimer_LatentMovementUnsupported"),
			*ScriptSource,
			TEXT("latent movement helpers should remain compile-boundary coverage until deterministic latent advance is available"),
			MakeArrayView(ExpectedDiagnostics))));
	}

	void SystemDelayCompilesWithoutDeterministicLatentAdvance()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		// Same latent boundary as SystemDelay: a single-duration UKismetSystemLibrary::Delay call does
		// not resolve because the bound latent signature requires FLatentActionInfo. Headless
		// coverage records this as a compile boundary rather than faking latent completion.
		const FString ScriptSource = TEXT(R"AS(
			UCLASS()
			class ACoverageTimerSystemDelayBoundaryActor : AActor
			{
				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					UKismetSystemLibrary::Delay(0.25f);
				}
			}
			)AS");
		const TArray<FString> ExpectedDiagnostics = { TEXT("Delay") };
		ASSERT_THAT(IsTrue(CompileAndExpectFailure(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageTimer_SystemDelayBoundary"),
			*ScriptSource,
			TEXT("UKismetSystemLibrary::Delay latent overload requires FLatentActionInfo and cannot complete synchronously in headless coverage"),
			MakeArrayView(ExpectedDiagnostics))));
	}
};

TEST_CASE("AngelscriptBind.Bindings.TimerBoundariesCoverage.TimerWithParameters", "[Bindings][TimerBoundariesCoverage]")
{
	FBindFixture_RuntimeTimerBoundariesCoverageTests_TimerBoundariesCoverage_0 FixtureInstance;
	FixtureInstance.TimerWithParameters();
}
TEST_CASE("AngelscriptBind.Bindings.TimerBoundariesCoverage.TimerDelegateLambdaSetTimerBoundary", "[Bindings][TimerBoundariesCoverage]")
{
	FBindFixture_RuntimeTimerBoundariesCoverageTests_TimerBoundariesCoverage_0 FixtureInstance;
	FixtureInstance.TimerDelegateLambdaSetTimerBoundary();
}
TEST_CASE("AngelscriptBind.Bindings.TimerBoundariesCoverage.TimerFirstDelay", "[Bindings][TimerBoundariesCoverage]")
{
	FBindFixture_RuntimeTimerBoundariesCoverageTests_TimerBoundariesCoverage_0 FixtureInstance;
	FixtureInstance.TimerFirstDelay();
}
TEST_CASE("AngelscriptBind.Bindings.TimerBoundariesCoverage.SystemDelay", "[Bindings][TimerBoundariesCoverage]")
{
	FBindFixture_RuntimeTimerBoundariesCoverageTests_TimerBoundariesCoverage_0 FixtureInstance;
	FixtureInstance.SystemDelay();
}
TEST_CASE("AngelscriptBind.Bindings.TimerBoundariesCoverage.TimerLambdaCapture", "[Bindings][TimerBoundariesCoverage]")
{
	FBindFixture_RuntimeTimerBoundariesCoverageTests_TimerBoundariesCoverage_0 FixtureInstance;
	FixtureInstance.TimerLambdaCapture();
}
TEST_CASE("AngelscriptBind.Bindings.TimerBoundariesCoverage.TimerDelegateLambdaSingleShotBoundary", "[Bindings][TimerBoundariesCoverage]")
{
	FBindFixture_RuntimeTimerBoundariesCoverageTests_TimerBoundariesCoverage_0 FixtureInstance;
	FixtureInstance.TimerDelegateLambdaSingleShotBoundary();
}
TEST_CASE("AngelscriptBind.Bindings.TimerBoundariesCoverage.LatentMovementFunctionsRemainCompileBoundaries", "[Bindings][TimerBoundariesCoverage]")
{
	FBindFixture_RuntimeTimerBoundariesCoverageTests_TimerBoundariesCoverage_0 FixtureInstance;
	FixtureInstance.LatentMovementFunctionsRemainCompileBoundaries();
}
TEST_CASE("AngelscriptBind.Bindings.TimerBoundariesCoverage.SystemDelayCompilesWithoutDeterministicLatentAdvance", "[Bindings][TimerBoundariesCoverage]")
{
	FBindFixture_RuntimeTimerBoundariesCoverageTests_TimerBoundariesCoverage_0 FixtureInstance;
	FixtureInstance.SystemDelayCompilesWithoutDeterministicLatentAdvance();
}

#endif
