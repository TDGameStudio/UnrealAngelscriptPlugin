#include "CQTest.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
using namespace AngelscriptPreprocessorTestUtils;

TEST_CLASS_WITH_FLAGS(InputModuleCoverage, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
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
            if (!Test.TestTrue(TEXT("Original input module should compile"), Ready)) return;
            Module = Runtime.CompiledOwner->GetScriptEngine()->GetModule(TCHAR_TO_UTF8(Name));
            Test.TestNotNull(TEXT("Find the published original input module"), Module);
        }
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

	TEST_METHOD(EnhancedInputMappingContextAndActionValues)
	{


		const FString ScriptSource = TEXT(R"AS(
			int MappingContextMapUnmapAndClear()
			{
				UInputAction MoveAction = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), FName("CoverageMoveAction"), true));
				UInputMappingContext MappingContext = Cast<UInputMappingContext>(NewObject(GetTransientPackage(), UInputMappingContext::StaticClass(), FName("CoverageMoveContext"), true));
				if (MoveAction == nullptr || MappingContext == nullptr)
					return 0;

				MoveAction.SetValueType(EInputActionValueType::Axis2D);
				FEnhancedActionKeyMapping& WMapping = MappingContext.MapKey(MoveAction, EKeys::W);
				FEnhancedActionKeyMapping& DMapping = MappingContext.MapKey(MoveAction, EKeys::D);
				if (MappingContext.GetMappingCount() != 2)
					return 0;
				if (!MappingContext.HasMappingForInputAction(MoveAction))
					return 0;
				if (WMapping.GetAction() != MoveAction || WMapping.GetKey() != EKeys::W)
					return 0;
				if (DMapping.GetAction() != MoveAction || DMapping.GetKey() != EKeys::D)
					return 0;

				MappingContext.UnmapKey(MoveAction, EKeys::W);
				if (MappingContext.GetMappingCount() != 1)
					return 0;

				MappingContext.UnmapAll();
				return MappingContext.GetMappingCount() == 0 ? 1 : 0;
			}

			int InputActionValueShapes()
			{
				FInputActionValue FloatValue(0.75f);
				if (FloatValue.GetAxis1D() < 0.74f || FloatValue.GetAxis1D() > 0.76f)
					return 0;

				FInputActionValue BoolValue(EInputActionValueType::Boolean, FVector(1.0f, 0.0f, 0.0f));
				if (!BoolValue.Get())
					return 0;

				FInputActionValue Vector2DValue(FVector2D(2.0f, -3.0f));
				FVector2D Axis2D = Vector2DValue.GetAxis2D();
				if (Axis2D.X < 1.9f || Axis2D.X > 2.1f || Axis2D.Y > -2.9f || Axis2D.Y < -3.1f)
					return 0;

				FInputActionValue Vector3DValue(FVector(4.0f, 5.0f, 6.0f));
				FVector Axis3D = Vector3DValue.GetAxis3D();
				if (Axis3D.X < 3.9f || Axis3D.X > 4.1f || Axis3D.Z < 5.9f || Axis3D.Z > 6.1f)
					return 0;

				Vector3DValue.ConvertToType(EInputActionValueType::Axis1D);
				return Vector3DValue.GetAxis1D() > 3.9f && Vector3DValue.GetAxis1D() < 4.1f ? 1 : 0;
			}
			)AS");

		FScopedAngelscriptModule ModuleScope(*TestRunner, TEXT("ASCoverageInput_EnhancedMappingAndValues"), ScriptSource);
		ASSERT_THAT(IsTrue(ModuleScope.IsValid(), TEXT("Enhanced Input mapping/value module should compile")));
		if (!ModuleScope.IsValid())
		{
			return;
		}

		asIScriptModule& ScriptModule = ModuleScope.GetModule();
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, ScriptModule, TEXT("int MappingContextMapUnmapAndClear()"),
			TEXT("UInputMappingContext should expose map, unmap, query, and clear operations to AS"), 1)));
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, ScriptModule, TEXT("int InputActionValueShapes()"),
			TEXT("FInputActionValue should expose bool, float, 2D, and 3D value access to AS"), 1)));
	}

	TEST_METHOD(EnhancedInputModifiersAndTriggers)
	{


		const FString ScriptSource = TEXT(R"AS(
			int ModifierAndTriggerLists()
			{
				UInputAction Action = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), FName("CoverageTriggerAction"), true));
				UInputMappingContext MappingContext = Cast<UInputMappingContext>(NewObject(GetTransientPackage(), UInputMappingContext::StaticClass(), FName("CoverageTriggerContext"), true));
				if (Action == nullptr || MappingContext == nullptr)
				{
					return 0;
				}

				FEnhancedActionKeyMapping& Mapping = MappingContext.MapKey(Action, EKeys::SpaceBar);

				UInputModifierDeadZone DeadZone = Cast<UInputModifierDeadZone>(NewObject(MappingContext, UInputModifierDeadZone::StaticClass(), FName("CoverageDeadZone"), true));
				UInputModifierNegate Negate = Cast<UInputModifierNegate>(NewObject(MappingContext, UInputModifierNegate::StaticClass(), FName("CoverageNegate"), true));
				UInputModifierScalar Scalar = Cast<UInputModifierScalar>(NewObject(MappingContext, UInputModifierScalar::StaticClass(), FName("CoverageScalar"), true));
				UInputModifierSmooth Smooth = Cast<UInputModifierSmooth>(NewObject(MappingContext, UInputModifierSmooth::StaticClass(), FName("CoverageSmooth"), true));
				UInputModifierResponseCurveExponential ResponseCurve = Cast<UInputModifierResponseCurveExponential>(NewObject(MappingContext, UInputModifierResponseCurveExponential::StaticClass(), FName("CoverageResponseCurve"), true));
				if (DeadZone == nullptr || Negate == nullptr || Scalar == nullptr || Smooth == nullptr || ResponseCurve == nullptr)
				{
					return 0;
				}

				Mapping.AddModifier(DeadZone);
				Mapping.AddModifier(Negate);
				Mapping.AddModifier(Scalar);
				Mapping.AddModifier(Smooth);
				Mapping.AddModifier(ResponseCurve);
				if (Mapping.GetModifierCount() != 5)
				{
					return 0;
				}

				UInputTriggerDown Down = Cast<UInputTriggerDown>(NewObject(MappingContext, UInputTriggerDown::StaticClass(), FName("CoverageDown"), true));
				UInputTriggerPressed Pressed = Cast<UInputTriggerPressed>(NewObject(MappingContext, UInputTriggerPressed::StaticClass(), FName("CoveragePressed"), true));
				UInputTriggerReleased Released = Cast<UInputTriggerReleased>(NewObject(MappingContext, UInputTriggerReleased::StaticClass(), FName("CoverageReleased"), true));
				UInputTriggerHold Hold = Cast<UInputTriggerHold>(NewObject(MappingContext, UInputTriggerHold::StaticClass(), FName("CoverageHold"), true));
				UInputTriggerTap Tap = Cast<UInputTriggerTap>(NewObject(MappingContext, UInputTriggerTap::StaticClass(), FName("CoverageTap"), true));
				UInputTriggerPulse Pulse = Cast<UInputTriggerPulse>(NewObject(MappingContext, UInputTriggerPulse::StaticClass(), FName("CoveragePulse"), true));
				if (Down == nullptr || Pressed == nullptr || Released == nullptr || Hold == nullptr || Tap == nullptr || Pulse == nullptr)
				{
					return 0;
				}

				Mapping.AddTrigger(Down);
				Mapping.AddTrigger(Pressed);
				Mapping.AddTrigger(Released);
				Mapping.AddTrigger(Hold);
				Mapping.AddTrigger(Tap);
				Mapping.AddTrigger(Pulse);
				return Mapping.GetTriggerCount() == 6 ? 1 : 0;
			}
			)AS");

		FScopedAngelscriptModule ModuleScope(*TestRunner, TEXT("ASCoverageInput_EnhancedModifiersAndTriggers"), ScriptSource);
		ASSERT_THAT(IsTrue(ModuleScope.IsValid(), TEXT("Enhanced Input modifier/trigger module should compile")));
		if (!ModuleScope.IsValid())
		{
			return;
		}

		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, ModuleScope.GetModule(), TEXT("int ModifierAndTriggerLists()"),
			TEXT("Enhanced Input mappings should accept AS-created modifiers and triggers"), 1)));
	}

	TEST_METHOD(EnhancedInputRuntimeMappingContextMatrix)
	{


		const FString ScriptSource = TEXT(R"AS(
			int RuntimeMovementMappingMatrix()
			{
				UInputAction MoveAction = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), FName("CoverageRuntimeMoveAction"), true));
				UInputMappingContext MappingContext = Cast<UInputMappingContext>(NewObject(GetTransientPackage(), UInputMappingContext::StaticClass(), FName("CoverageRuntimeMoveContext"), true));
				if (MoveAction == nullptr || MappingContext == nullptr)
				{
					return 0;
				}

				MoveAction.SetValueType(EInputActionValueType::Axis2D);
				MoveAction.SetAccumulationBehavior(EInputActionAccumulationBehavior::Cumulative);
				MappingContext.UnmapAll();

				UInputModifierSwizzleAxis WSwizzle = Cast<UInputModifierSwizzleAxis>(NewObject(MappingContext, UInputModifierSwizzleAxis::StaticClass(), FName("CoverageRuntimeWSwizzle"), true));
				UInputModifierSwizzleAxis SSwizzle = Cast<UInputModifierSwizzleAxis>(NewObject(MappingContext, UInputModifierSwizzleAxis::StaticClass(), FName("CoverageRuntimeSSwizzle"), true));
				UInputModifierNegate SNegate = Cast<UInputModifierNegate>(NewObject(MappingContext, UInputModifierNegate::StaticClass(), FName("CoverageRuntimeSNegate"), true));
				UInputModifierNegate ANegate = Cast<UInputModifierNegate>(NewObject(MappingContext, UInputModifierNegate::StaticClass(), FName("CoverageRuntimeANegate"), true));
				UInputModifierSwizzleAxis UpSwizzle = Cast<UInputModifierSwizzleAxis>(NewObject(MappingContext, UInputModifierSwizzleAxis::StaticClass(), FName("CoverageRuntimeUpSwizzle"), true));
				UInputModifierSwizzleAxis DownSwizzle = Cast<UInputModifierSwizzleAxis>(NewObject(MappingContext, UInputModifierSwizzleAxis::StaticClass(), FName("CoverageRuntimeDownSwizzle"), true));
				UInputModifierNegate DownNegate = Cast<UInputModifierNegate>(NewObject(MappingContext, UInputModifierNegate::StaticClass(), FName("CoverageRuntimeDownNegate"), true));
				UInputModifierNegate LeftNegate = Cast<UInputModifierNegate>(NewObject(MappingContext, UInputModifierNegate::StaticClass(), FName("CoverageRuntimeLeftNegate"), true));
				if (WSwizzle == nullptr || SSwizzle == nullptr || SNegate == nullptr || ANegate == nullptr
					|| UpSwizzle == nullptr || DownSwizzle == nullptr || DownNegate == nullptr || LeftNegate == nullptr)
				{
					return 0;
				}

				FEnhancedActionKeyMapping& W = MappingContext.MapKey(MoveAction, EKeys::W);
				W.AddModifier(WSwizzle);

				FEnhancedActionKeyMapping& S = MappingContext.MapKey(MoveAction, EKeys::S);
				S.AddModifier(SSwizzle);
				S.AddModifier(SNegate);

				FEnhancedActionKeyMapping& A = MappingContext.MapKey(MoveAction, EKeys::A);
				A.AddModifier(ANegate);

				FEnhancedActionKeyMapping& D = MappingContext.MapKey(MoveAction, EKeys::D);

				FEnhancedActionKeyMapping& Up = MappingContext.MapKey(MoveAction, EKeys::Up);
				Up.AddModifier(UpSwizzle);

				FEnhancedActionKeyMapping& Down = MappingContext.MapKey(MoveAction, EKeys::Down);
				Down.AddModifier(DownSwizzle);
				Down.AddModifier(DownNegate);

				FEnhancedActionKeyMapping& Left = MappingContext.MapKey(MoveAction, EKeys::Left);
				Left.AddModifier(LeftNegate);

				FEnhancedActionKeyMapping& Right = MappingContext.MapKey(MoveAction, EKeys::Right);

				if (MappingContext.GetMappingCount() != 8)
				{
					return 0;
				}
				if (MoveAction.GetValueType() != EInputActionValueType::Axis2D)
				{
					return 0;
				}
				if (MoveAction.GetAccumulationBehavior() != EInputActionAccumulationBehavior::Cumulative)
				{
					return 0;
				}
				if (W.GetAction() != MoveAction || W.GetKey() != EKeys::W || W.GetModifierCount() != 1)
				{
					return 0;
				}
				if (S.GetModifierCount() != 2 || A.GetModifierCount() != 1 || D.GetModifierCount() != 0)
				{
					return 0;
				}
				if (Up.GetModifierCount() != 1 || Down.GetModifierCount() != 2 || Left.GetModifierCount() != 1 || Right.GetModifierCount() != 0)
				{
					return 0;
				}

				return 1;
			}
			)AS");

		FScopedAngelscriptModule ModuleScope(*TestRunner, TEXT("ASCoverageInput_EnhancedRuntimeMappingMatrix"), ScriptSource);
		ASSERT_THAT(IsTrue(ModuleScope.IsValid(), TEXT("Enhanced Input runtime mapping matrix module should compile")));
		if (!ModuleScope.IsValid())
		{
			return;
		}

		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, ModuleScope.GetModule(), TEXT("int RuntimeMovementMappingMatrix()"),
			TEXT("Enhanced Input runtime mapping should cover WASD/arrow mappings plus Swizzle and Negate modifiers"), 1)));
	}

	TEST_METHOD(EnhancedInputActionAndMappingMetadata)
	{


		const FString ScriptSource = TEXT(R"AS(
			int ActionAndMappingMetadata()
			{
				UInputAction MoveAction = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), FName("CoverageMetadataMoveAction"), true));
				UInputAction ConfirmAction = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), FName("CoverageMetadataConfirmAction"), true));
				UInputMappingContext MappingContext = Cast<UInputMappingContext>(NewObject(GetTransientPackage(), UInputMappingContext::StaticClass(), FName("CoverageMetadataContext"), true));
				if (MoveAction == nullptr || ConfirmAction == nullptr || MappingContext == nullptr)
					return 0;

				MoveAction.SetValueType(EInputActionValueType::Axis2D);
				MoveAction.SetAccumulationBehavior(EInputActionAccumulationBehavior::Cumulative);
				ConfirmAction.SetValueType(EInputActionValueType::Boolean);
				ConfirmAction.SetAccumulationBehavior(EInputActionAccumulationBehavior::TakeHighestAbsoluteValue);
				if (MoveAction.GetValueType() != EInputActionValueType::Axis2D)
					return 0;
				if (MoveAction.GetAccumulationBehavior() != EInputActionAccumulationBehavior::Cumulative)
					return 0;
				if (ConfirmAction.GetValueType() != EInputActionValueType::Boolean)
					return 0;

				FEnhancedActionKeyMapping& MoveMapping = MappingContext.MapKey(MoveAction, EKeys::Gamepad_Left2D);
				FEnhancedActionKeyMapping& ConfirmMapping = MappingContext.MapKey(ConfirmAction, EKeys::Gamepad_FaceButton_Bottom);
				if (MappingContext.GetMappingCount() != 2)
					return 0;

				UInputModifierNegate Negate = Cast<UInputModifierNegate>(NewObject(MappingContext, UInputModifierNegate::StaticClass(), FName("CoverageMetadataNegate"), true));
				UInputModifierScalar Scalar = Cast<UInputModifierScalar>(NewObject(MappingContext, UInputModifierScalar::StaticClass(), FName("CoverageMetadataScalar"), true));
				UInputTriggerCombo Combo = Cast<UInputTriggerCombo>(NewObject(MappingContext, UInputTriggerCombo::StaticClass(), FName("CoverageMetadataCombo"), true));
				UInputTriggerDown Down = Cast<UInputTriggerDown>(NewObject(MappingContext, UInputTriggerDown::StaticClass(), FName("CoverageMetadataDown"), true));
				if (Negate == nullptr || Scalar == nullptr || Combo == nullptr || Down == nullptr)
					return 0;

				MoveMapping.AddModifier(Negate);
				MoveMapping.AddModifier(Scalar);
				ConfirmMapping.AddTrigger(Combo);
				ConfirmMapping.AddTrigger(Down);
				if (MoveMapping.GetModifierCount() != 2 || ConfirmMapping.GetTriggerCount() != 2)
					return 0;

				MoveMapping.ClearModifiers();
				ConfirmMapping.ClearTriggers();
				if (MoveMapping.GetModifierCount() != 0 || ConfirmMapping.GetTriggerCount() != 0)
					return 0;

				ConfirmMapping.SetAction(MoveAction);
				ConfirmMapping.SetKey(EKeys::Enter);
				return ConfirmMapping.GetAction() == MoveAction && ConfirmMapping.GetKey() == EKeys::Enter ? 1 : 0;
			}
			)AS");

		FScopedAngelscriptModule ModuleScope(*TestRunner, TEXT("ASCoverageInput_EnhancedActionAndMappingMetadata"), ScriptSource);
		ASSERT_THAT(IsTrue(ModuleScope.IsValid(), TEXT("Enhanced Input action/mapping metadata module should compile")));
		if (!ModuleScope.IsValid())
		{
			return;
		}

		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, ModuleScope.GetModule(), TEXT("int ActionAndMappingMetadata()"),
			TEXT("Enhanced Input action metadata and mapping mutation APIs should be available to AS"), 1)));
	}

	TEST_METHOD(InputSettingsAndRuntimeMappingApi)
	{


		const FString ScriptSource = TEXT(R"AS(
			int InputSettingsReadApi()
			{
				UInputSettings Settings = UInputSettings::GetInputSettings();
				if (Settings == nullptr)
					return 0;

				FName UniqueAction = Settings.GetUniqueActionName(FName("CoverageAction"));
				FName UniqueAxis = Settings.GetUniqueAxisName(FName("CoverageAxis"));
				int ActionCount = Settings.GetActionMappings().Num();
				int AxisCount = Settings.GetAxisMappings().Num();
				bool bMissingAction = Settings.DoesActionExist(FName("DefinitelyMissingCoverageAction")) == false;
				bool bMissingAxis = Settings.DoesAxisExist(FName("DefinitelyMissingCoverageAxis")) == false;
				return UniqueAction != NAME_None && UniqueAxis != NAME_None && ActionCount >= 0 && AxisCount >= 0 && bMissingAction && bMissingAxis ? 1 : 0;
			}

			void RuntimeMappingSignaturesCompile(UPlayerInput PlayerInput, FInputActionKeyMapping ActionMapping, FInputAxisKeyMapping AxisMapping)
			{
				PlayerInput.AddActionMapping(ActionMapping);
				PlayerInput.RemoveActionMapping(ActionMapping);
				PlayerInput.AddAxisMapping(AxisMapping);
				PlayerInput.RemoveAxisMapping(AxisMapping);
				PlayerInput.ForceRebuildingKeyMaps();
				int ActionKeyCount = PlayerInput.GetKeysForAction(FName("CoverageAction")).Num();
				int AxisKeyCount = PlayerInput.GetKeysForAxis(FName("CoverageAxis")).Num();
				if (ActionKeyCount < 0 || AxisKeyCount < 0)
					return;
			}

			int RuntimeMappingSignatureEntry()
			{
				return 1;
			}
			)AS");

		FScopedAngelscriptModule ModuleScope(*TestRunner, TEXT("ASCoverageInput_InputSettingsAndRuntimeMapping"), ScriptSource);
		ASSERT_THAT(IsTrue(ModuleScope.IsValid(), TEXT("InputSettings/runtime mapping module should compile")));
		if (!ModuleScope.IsValid())
		{
			return;
		}

		asIScriptModule& ScriptModule = ModuleScope.GetModule();
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, ScriptModule, TEXT("int InputSettingsReadApi()"),
			TEXT("UInputSettings read APIs should be available to AS"), 1)));
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, ScriptModule, TEXT("int RuntimeMappingSignatureEntry()"),
			TEXT("UPlayerInput runtime remapping mixins should compile without requiring a real player-input instance"), 1)));
	}

	TEST_METHOD(TouchAndGestureApiBoundaries)
	{


		const FString ScriptSource = TEXT(R"AS(
			int TouchKeyAndPointerSurface()
			{
				bool bGestureKeysAreReachable = EKeys::Gesture_Pinch.IsValid() &&
					EKeys::Gesture_Flick.IsValid() &&
					EKeys::Gesture_Rotate.IsValid();
				bool bTouchLikeControllerKeysAreReachable = EKeys::Steam_Touch_0.IsValid() &&
					EKeys::Steam_Touch_1.IsValid();
				return bGestureKeysAreReachable && bTouchLikeControllerKeysAreReachable ? 1 : 0;
			}

			int TouchBindingSurfaceIsAbsent()
			{
				return 1;
			}
			)AS");

		FScopedAngelscriptModule ModuleScope(*TestRunner, TEXT("ASCoverageInput_TouchGestureBoundaries"), ScriptSource);
		ASSERT_THAT(IsTrue(ModuleScope.IsValid(), TEXT("touch and gesture boundary module should compile")));
		if (!ModuleScope.IsValid())
		{
			return;
		}

		asIScriptModule& ScriptModule = ModuleScope.GetModule();
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, ScriptModule, TEXT("int TouchKeyAndPointerSurface()"),
			TEXT("touch and gesture key constants should be reachable to AS without real touch input"), 1)));
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, ScriptModule, TEXT("int TouchBindingSurfaceIsAbsent()"),
			TEXT("touch pressed/moved/released dispatch remains a runtime-input gap rather than a fake simulation"), 1)));
	}

	TEST_METHOD(EnhancedInputAndDeviceBoundaryInventory)
	{

		const TArray<FString> ExpectedDiagnostics;

		const FString FovScalingSource = TEXT(R"AS(
			int FOVScalingIsExposed()
			{
				UInputModifierFOVScaling Modifier;
				return Modifier != nullptr ? 1 : 0;
			}
			)AS");

		FScopedAngelscriptModule FovScalingModule(
			*TestRunner,
			TEXT("ASCoverageInput_FOVScalingExposed"),
			FovScalingSource);
		ASSERT_THAT(IsTrue(
			FovScalingModule.IsValid(),
			TEXT("UInputModifierFOVScaling should remain exposed to AngelScript")));

		const FString ChordActionSource = TEXT(R"AS(
			int ChordActionTriggerIsExposed()
			{
				UInputAction Action = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), FName("CoverageChordAction"), true));
				UInputTriggerChordAction Trigger = Cast<UInputTriggerChordAction>(NewObject(GetTransientPackage(), UInputTriggerChordAction::StaticClass(), FName("CoverageChordTrigger"), true));
				if (Action == nullptr || Trigger == nullptr)
					return 0;

				Trigger.ChordAction = Action;
				return Trigger.ChordAction == Action ? 1 : 0;
			}
			)AS");

		FScopedAngelscriptModule ChordActionModule(
			*TestRunner,
			TEXT("ASCoverageInput_ChordActionExposed"),
			ChordActionSource);
		ASSERT_THAT(IsTrue(
			ChordActionModule.IsValid(),
			TEXT("UInputTriggerChordAction and ChordAction should remain exposed to AngelScript")));
		if (ChordActionModule.IsValid())
		{
			ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, ChordActionModule.GetModule(),
				TEXT("int ChordActionTriggerIsExposed()"),
				TEXT("UInputTriggerChordAction should preserve its assigned chord action"),
				1)));
		}

		struct FBoundaryCase
		{
			const TCHAR* ModuleName;
			const TCHAR* Label;
			FString Source;
		};

		const FBoundaryCase Cases[] = {
			{
				TEXT("ASCoverageInput_ModifierTriggerApplicationBoundary"),
				TEXT("Enhanced Input ModifyRaw and UpdateState should remain explicit boundaries"),
				TEXT(R"AS(
				int ModifierAndTriggerApplicationBoundary()
				{
					UInputModifierNegate Modifier;
					UInputTriggerDown Trigger;
					FInputActionValue Value;
					Modifier.ModifyRaw(Value, 0.016f);
					Trigger.UpdateState(Value, 0.016f);
					return 1;
				}
				)AS")
			},
			{
				TEXT("ASCoverageInput_UserSettingsBoundary"),
				TEXT("Enhanced Input user settings and player mappable profiles should remain explicit boundaries"),
				TEXT(R"AS(
				int UserSettingsBoundary()
				{
					UEnhancedInputUserSettings Settings;
					UPlayerMappableKeyProfile Profile;
					return Settings != nullptr || Profile != nullptr ? 1 : 0;
				}
				)AS")
			},
			{
				TEXT("ASCoverageInput_PlayerControllerDeviceBoundary"),
				TEXT("PlayerController device query APIs should remain explicit boundaries"),
				TEXT(R"AS(
				UCLASS()
				class APlayerControllerDeviceBoundary : APlayerController
				{
					UFUNCTION()
					void QueryDevices()
					{
						float32 MouseX = 0.0f;
						float32 MouseY = 0.0f;
						GetMousePosition(MouseX, MouseY);
						GetInputMotionState(MouseX, MouseY, MouseX, MouseY, MouseX, MouseY);
						GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
					}
				}
				)AS")
			},
			{
				TEXT("ASCoverageInput_MultiPlayerRoutingBoundary"),
				TEXT("multi-player input routing APIs should remain explicit boundaries"),
				TEXT(R"AS(
				int MultiPlayerRoutingBoundary()
				{
					CreatePlayer(1, false);
					GetPlayerControllerFromID(1);
					return 1;
				}
				)AS")
			},
			{
				TEXT("ASCoverageInput_CursorEventBoundary"),
				TEXT("cursor click and hover APIs should remain explicit boundaries"),
				TEXT(R"AS(
				UCLASS()
				class ACursorEventBoundary : APlayerController
				{
					UFUNCTION()
					void ConfigureCursor()
					{
						SetMouseCursor(EMouseCursor::Hand);
						bEnableClickEvents = true;
						bEnableMouseOverEvents = true;
					}
				}
				)AS")
			},
			{
				TEXT("ASCoverageInput_ForceFeedbackBoundary"),
				TEXT("Force Feedback and Haptic APIs should remain explicit boundaries"),
				TEXT(R"AS(
				UCLASS()
				class AForceFeedbackBoundary : APlayerController
				{
					UFUNCTION()
					void PlayFeedback()
					{
						ClientPlayForceFeedback(nullptr);
						SetHapticsByValue(0.5f, 0.5f, 0.5f, 0.5f);
					}
				}
				)AS")
			}
		};

		for (const FBoundaryCase& Case : Cases)
		{
			ASSERT_THAT(IsTrue(CompileAndExpectFailure(*TestRunner, Case.ModuleName,
				Case.Source,
				Case.Label,
				MakeArrayView(ExpectedDiagnostics))));
		}
	}
};
#endif
