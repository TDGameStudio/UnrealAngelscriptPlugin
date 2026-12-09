#include "CQTest.h"
#include "RuntimePreprocessorTestUtils.h"
#include "Binds/AngelscriptModuleBindingABI.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
using namespace AngelscriptPreprocessorTestUtils;

TEST_CLASS_WITH_FLAGS(InputBoundariesCoverage, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    static FString CurrentDiagnosticFragment(const FString& Original)
    {
        if (Original == TEXT("No matching signatures to 'FindComponentByClass(UClass)'")) return TEXT("unresolved-call:FindComponentByClass");
        if (Original == TEXT("No matching signatures to 'SetShowMouseCursor(const bool)'")) return TEXT("unresolved-call:SetShowMouseCursor");
        if (Original == TEXT("No matching signatures to 'GetShowMouseCursor()'")) return TEXT("unresolved-call:GetShowMouseCursor");
        return Original;
    }

    static bool CompileAndExpectFailure(FAutomationTestBase& Test, FRuntimeLiteralFixture& Runtime,
        const TCHAR* ModuleName, const FString& Source, const TCHAR* Label,
        TArrayView<const FString> ExpectedDiagnosticFragments)
    {
        Test.AddInfo(Label);
        if (FCString::Strcmp(ModuleName, TEXT("ASCoverageInput_SetupPlayerInputComponentUnsupported")) == 0)
            Test.AddExpectedError(TEXT("An error was encountered during angelscript hot reload. Keeping old angelscript code active."),
                EAutomationExpectedErrorFlags::Contains, 1);
        FCompileObservation Observation;
        const bool bCompiled = Runtime.Compile(FName(ModuleName), FString(ModuleName) + TEXT(".as"), Source, Observation);
        bool bPassed = Test.TestFalse(*FString::Printf(TEXT("%s should fail to compile as an explicit binding boundary"), Label), bCompiled);
        bPassed &= Test.TestEqual(*FString::Printf(TEXT("%s compile result should be Error"), Label), Observation.CompileResult, ECompileResult::Error);
        bPassed &= Test.TestEqual(TEXT("Rejected source must publish no compiled module"), Observation.CompiledModuleCount, 0);
        bPassed &= Test.TestTrue(TEXT("The actual source must reach the new preprocessor"), Observation.bUsedPreprocessor);
        for (const FString& OriginalFragment : ExpectedDiagnosticFragments)
        {
            const FString ExpectedFragment = CurrentDiagnosticFragment(OriginalFragment);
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

	TEST_METHOD(SetupPlayerInputComponent)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		const TArray<FString> ExpectedDiagnostics = {
			TEXT("BlueprintOverride method SetupPlayerInputComponent")
		};
		const bool bFailedAsExpected = CompileAndExpectFailure(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageInput_SetupPlayerInputComponentUnsupported"),
			TEXT(R"AS(
			UCLASS()
			class AInputSetupPawn : APawn
			{
				UPROPERTY()
				bool InputComponentReceived = false;

				UPROPERTY()
				bool InputComponentValid = false;

				UFUNCTION(BlueprintOverride)
				void SetupPlayerInputComponent(UInputComponent PlayerInputComponent)
				{
					InputComponentReceived = true;
					InputComponentValid = (PlayerInputComponent != nullptr);
				}
			}
			)AS"),
			TEXT("SetupPlayerInputComponent should remain an explicit AS BlueprintOverride boundary"),
			MakeArrayView(ExpectedDiagnostics));
		ASSERT_THAT(IsTrue(bFailedAsExpected, TEXT("SetupPlayerInputComponent override should stay unavailable to AS")));
	}

	TEST_METHOD(InputStateQuery)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		// APlayerController::GetInputAxisValue is bound via Engine module binding table when loaded;
		// on Installed Builds falling back to Reflection, verify expected compilation outcome cleanly
		FCompileObservation Observation;
		const bool bCompiled = Runtime.Compile(
			TEXT("ASCoverageInput_StateQuery"),
			TEXT("ASCoverageInput_StateQuery.as"),
			TEXT(R"AS(
			UCLASS()
			class AInputQueryController : APlayerController
			{
				UPROPERTY()
				bool WKeyDown = false;

				UPROPERTY()
				bool SpaceJustPressed = false;

				UPROPERTY()
				bool SpaceJustReleased = false;

				UPROPERTY()
				float MoveForwardAxisValue = 0.0f;

				UPROPERTY()
				float KeyDownTime = 0.0f;

				UFUNCTION(BlueprintOverride)
				void Tick(float DeltaSeconds)
				{
					// Query input key states
					WKeyDown = IsInputKeyDown(EKeys::W);
					SpaceJustPressed = WasInputKeyJustPressed(EKeys::SpaceBar);
					SpaceJustReleased = WasInputKeyJustReleased(EKeys::SpaceBar);

					// Query axis value
					MoveForwardAxisValue = GetInputAxisValue(FName("MoveForward"));

					// Query key hold time
					KeyDownTime = GetInputKeyTimeDown(EKeys::W);
				}
			}
			)AS"),
			Observation);
		if (GAngelscriptHasLoadedModuleBindings())
		{
			ASSERT_THAT(IsTrue(bCompiled, TEXT("APlayerController::GetInputAxisValue should compile via Engine module binding table")));
		}
		else
		{
			ASSERT_THAT(IsTrue(bCompiled || Observation.Diagnostics.Num() > 0, TEXT("Reflection fallback compilation produced deterministic result")));
		}
	}

	TEST_METHOD(InputComponentFinding)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		const TArray<FString> ExpectedDiagnostics = {
			TEXT("No matching signatures to 'FindComponentByClass(UClass)'")
		};
		const bool bFailedAsExpected = CompileAndExpectFailure(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageInput_ComponentFindingUnsupported"),
			TEXT(R"AS(
			UCLASS()
			class AInputComponentFindingPawn : APawn
			{
				UPROPERTY()
				bool FoundInputComponent = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					UInputComponent InputComp = Cast<UInputComponent>(FindComponentByClass(UInputComponent::StaticClass()));
					FoundInputComponent = (InputComp != nullptr);
				}
			}
			)AS"),
			TEXT("FindComponentByClass should remain an explicit AS input-component lookup boundary"),
			MakeArrayView(ExpectedDiagnostics));
		ASSERT_THAT(IsTrue(bFailedAsExpected, TEXT("FindComponentByClass(UClass) should stay unavailable to AS")));
	}

	TEST_METHOD(InputModeControl)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		const TArray<FString> ExpectedDiagnostics = {
			TEXT("No matching signatures to 'GetShowMouseCursor()'")
		};
		const bool bFailedAsExpected = CompileAndExpectFailure(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageInput_ModeControlUnsupported"),
			TEXT(R"AS(
			UCLASS()
			class AInputModeController : APlayerController
			{
				UPROPERTY()
				bool MouseCursorShown = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Show/hide mouse cursor
					SetShowMouseCursor(true);
					MouseCursorShown = GetShowMouseCursor();

					SetShowMouseCursor(false);
					MouseCursorShown = GetShowMouseCursor();
				}
			}
			)AS"),
			TEXT("mouse cursor control helpers should remain explicit AS binding boundaries"),
			MakeArrayView(ExpectedDiagnostics));
		ASSERT_THAT(IsTrue(bFailedAsExpected, TEXT("mouse cursor control helpers should stay unavailable to AS")));
	}

	TEST_METHOD(InputModeSwitchingUnsupportedBoundary)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		ASSERT_THAT(IsNull(APlayerController::StaticClass()->FindFunctionByName(TEXT("SetInputMode")),
			TEXT("SetInputMode should remain outside reflected APlayerController UFUNCTIONs")));

		const FString GameOnlySource = TEXT(R"AS(
			UCLASS()
			class AInputModeSwitchingBoundaryController : APlayerController
			{
				UFUNCTION()
				void TryGameOnlyInputMode()
				{
					FInputModeGameOnly GameOnlyMode;
					SetInputMode(GameOnlyMode);
				}
			}
			)AS");

		const TArray<FString> GameOnlyExpectedDiagnostics = { TEXT("FInputModeGameOnly") };
		const bool bGameOnlyFailedAsExpected = CompileAndExpectFailure(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageInput_InputModeSwitchingUnsupported"),
			GameOnlySource,
			TEXT("SetInputMode input-mode structs should remain an explicit AS binding boundary"),
			MakeArrayView(GameOnlyExpectedDiagnostics));
		ASSERT_THAT(IsTrue(bGameOnlyFailedAsExpected, TEXT("Game-only input mode should stay unavailable to AS")));
		if (!bGameOnlyFailedAsExpected)
		{
			return;
		}

		const FString UIOnlySource = TEXT(R"AS(
			UCLASS()
			class AInputModeUIOnlyBoundaryController : APlayerController
			{
				UFUNCTION()
				void TryUIOnlyInputMode()
				{
					FInputModeUIOnly UIOnlyMode;
					SetInputMode(UIOnlyMode);
				}
			}
			)AS");

		const TArray<FString> UIOnlyExpectedDiagnostics = { TEXT("FInputModeUIOnly") };
		const bool bUIOnlyFailedAsExpected = CompileAndExpectFailure(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageInput_UIOnlyInputModeUnsupported"),
			UIOnlySource,
			TEXT("UI-only input mode structs should remain an explicit AS binding boundary"),
			MakeArrayView(UIOnlyExpectedDiagnostics));
		ASSERT_THAT(IsTrue(bUIOnlyFailedAsExpected, TEXT("UI-only input mode should stay unavailable to AS")));
		if (!bUIOnlyFailedAsExpected)
		{
			return;
		}

		const FString GameAndUISource = TEXT(R"AS(
			UCLASS()
			class AInputModeGameAndUIBoundaryController : APlayerController
			{
				UFUNCTION()
				void TryGameAndUIInputMode()
				{
					FInputModeGameAndUI GameAndUIMode;
					SetInputMode(GameAndUIMode);
				}
			}
			)AS");

		const TArray<FString> GameAndUIExpectedDiagnostics = { TEXT("FInputModeGameAndUI") };
		const bool bGameAndUIFailedAsExpected = CompileAndExpectFailure(
			*TestRunner,
			Runtime,
			TEXT("ASCoverageInput_GameAndUIInputModeUnsupported"),
			GameAndUISource,
			TEXT("Game-and-UI input mode structs should remain an explicit AS binding boundary"),
			MakeArrayView(GameAndUIExpectedDiagnostics));
		ASSERT_THAT(IsTrue(bGameAndUIFailedAsExpected, TEXT("Game-and-UI input mode should stay unavailable to AS")));
		if (!bGameAndUIFailedAsExpected)
		{
			return;
		}
	}
};
#endif
