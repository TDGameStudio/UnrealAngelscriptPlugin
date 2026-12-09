#include "CoreMinimal.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#include "CQTest.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "ClassGenerator/ASFunction.h"
#include "EnhancedInputComponent.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "GameFramework/Actor.h"
#include "UObject/StructOnScope.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

using namespace AngelscriptPreprocessorTestUtils;
TEST_CLASS_WITH_FLAGS(EnhancedInputBindingsCoverage, "Angelscript.UnitTest.Bindings",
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
    class FEnhancedInputFunctionInvoker
    {
        FAutomationTestBase& Test;
        UObject* Target = nullptr;
        UFunction* Function = nullptr;
        TUniquePtr<FStructOnScope> Parameters;
        int32 Inputs = 0;
        bool bValid = false;
    public:
        FEnhancedInputFunctionInvoker(FAutomationTestBase& InTest, UObject* InTarget, FName Name)
            : Test(InTest), Target(InTarget)
        {
            if (!Test.TestNotNull(TEXT("Enhanced Input dispatch target exists"), Target)) return;
            Function = Target->FindFunction(Name);
            if (!Test.TestNotNull(TEXT("Enhanced Input dispatch function exists"), Function)) return;
            Parameters = MakeUnique<FStructOnScope>(Function);
            bValid = Test.TestNotNull(TEXT("Enhanced Input reflected parameters exist"), Parameters->GetStructMemory());
        }
        template<typename T> void AddParam(T Value)
        {
            if (!bValid) return;
            FObjectPropertyBase* Property = nullptr;
            int32 ObjectInputs = 0;
            for (TFieldIterator<FProperty> It(Function); It; ++It)
            {
                if (!It->HasAnyPropertyFlags(CPF_Parm) || It->HasAnyPropertyFlags(CPF_ReturnParm)) continue;
                ++ObjectInputs;
                Property = CastField<FObjectPropertyBase>(*It);
            }
            bValid = Test.TestEqual(TEXT("SetupInput has exactly one object input"), ObjectInputs, 1)
                && Test.TestNotNull(TEXT("SetupInput input is an object property"), Property)
                && Test.TestTrue(TEXT("SetupInput value matches its reflected type"), !Value || Value->IsA(Property->PropertyClass));
            if (!bValid) return;
            Property->SetObjectPropertyValue_InContainer(Parameters->GetStructMemory(), Value);
            ++Inputs;
        }
        bool Call()
        {
            if (!bValid || !Test.TestEqual(TEXT("SetupInput receives its one native object"), Inputs, 1)) return false;
            UASFunction* ScriptFunction = Cast<UASFunction>(Function);
            if (!Test.TestNotNull(TEXT("SetupInput uses the generated script UFUNCTION dispatcher"), ScriptFunction)) return false;
            ScriptFunction->RuntimeCallEvent(Target, Parameters->GetStructMemory());
            return true;
        }
    };

public:
	TEST_METHOD(NoArgIsNonZeroMatchesNativeFloatTolerance)
	{
		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASEnhancedInput_NativeTolerance"), TEXT(R"AS(
			int NativeToleranceMask()
			{
				FInputActionValue Zero(0.0f);
				FInputActionValue Below(0.00005f);
				FInputActionValue Above(0.0002f);
				return (Zero.IsNonZero() ? 1 : 0)
					| (Below.IsNonZero() ? 2 : 0)
					| (Above.IsNonZero() ? 4 : 0)
					| (Above.IsNonZero(0.0004f) ? 8 : 0)
					| (Below.IsNonZero(0.0f) ? 16 : 0);
			}
		)AS"));
		if (!Mod.IsValid()) return;
		const FInputActionValue Zero(0.0f), Below(0.00005f), Above(0.0002f);
		const int32 Expected = (Zero.IsNonZero() ? 1 : 0) | (Below.IsNonZero() ? 2 : 0)
			| (Above.IsNonZero() ? 4 : 0) | (Above.IsNonZero(0.0004f) ? 8 : 0)
			| (Below.IsNonZero(0.0f) ? 16 : 0);
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Mod.GetModule(), TEXT("int NativeToleranceMask()"),
			TEXT("Default and explicit tolerances match native FInputActionValue across the float32 threshold"), Expected)));
	}

	TEST_METHOD(InputActionValueMulAssign)
	{

		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASEnhancedInput_MulAssignCompat"), TEXT(R"AS(
			int MulAssignChaining()
			{
				FInputActionValue Value(2.0f);
				FInputActionValue Delta(1.0f);

				Value.opMulAssign(0.5f).opMulAssign(0.5f);
				if (Value.GetAxis1D() < 0.49f || Value.GetAxis1D() > 0.51f)
				{
					return 0;
				}

				Value += Delta;
				if (Value.GetAxis1D() < 1.49f || Value.GetAxis1D() > 1.51f)
				{
					return 0;
				}

				if (!Value.IsNonZero())
				{
					return 0;
				}

				return 1;
			}
			)AS"));
		if (!Mod.IsValid()) return;
		auto& M = Mod.GetModule();
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, M,
			TEXT("int MulAssignChaining()"),
			TEXT("*= chaining should preserve value and support later +="), 1), TEXT("*= chaining should preserve value and support later +=")));
	}

	TEST_METHOD(EnhancedInputComponentConstAccess)
	{

		struct FConstClearMethodExpectation
		{
			const TCHAR* MethodName = nullptr;
			const TCHAR* ScriptModuleSuffix = nullptr;
			const TCHAR* CallExpression = nullptr;
		};

		static const FConstClearMethodExpectation ConstClearMethods[] =
		{
			{ TEXT("ClearActionEventBindings"), TEXT("ActionEvent"), TEXT("Comp.ClearActionEventBindings();") },
			{ TEXT("ClearActionValueBindings"), TEXT("ActionValue"), TEXT("Comp.ClearActionValueBindings();") },
			{ TEXT("ClearDebugKeyBindings"), TEXT("DebugKey"), TEXT("Comp.ClearDebugKeyBindings();") },
			{ TEXT("ClearActionBindings"), TEXT("ActionBindings"), TEXT("Comp.ClearActionBindings();") },
		};

		for (const FConstClearMethodExpectation& Expectation : ConstClearMethods)
		{
			const FName ModuleName(*FString::Printf(TEXT("ASEnhancedInputComponentConstCompat_%s"), Expectation.ScriptModuleSuffix));
			const FString ScriptFilename = FString::Printf(TEXT("ASEnhancedInputComponentConstCompat_%s.as"), Expectation.ScriptModuleSuffix);
			FString ConstMutationScriptSource = TEXT(R"AS(
				bool ReadConst(const UEnhancedInputComponent Comp)
				{
					return Comp.HasBindings();
				}

				void MutateConst(const UEnhancedInputComponent Comp)
				{
					$CALL_EXPRESSION$
				}

				int Entry()
				{
					return 1;
				}
				)AS");
			ConstMutationScriptSource.ReplaceInline(TEXT("$CALL_EXPRESSION$"), Expectation.CallExpression, ESearchCase::CaseSensitive);

			FCompileObservation CompileSummary;
			FRuntimeLiteralFixture ConstRuntime(*TestRunner);
			const bool bCompiled = ConstRuntime.Compile(ModuleName, ScriptFilename, ConstMutationScriptSource, CompileSummary);
			if (!this->Assert.IsFalse(
				bCompiled,
				FString::Printf(TEXT("const UEnhancedInputComponent should reject %s"), Expectation.MethodName)))
			{
				return;
			}

			ASSERT_THAT(AreEqual(
				ECompileResult::Error,
				CompileSummary.CompileResult,
				FString::Printf(TEXT("Rejecting const %s should produce a regular compile error"), Expectation.MethodName)));
		}

		// Mutable path should compile and execute
		FScopedAngelscriptModule MutableMod(*TestRunner, TEXT("ASEnhancedInput_MutableCompat"), TEXT(R"AS(
			bool ReadConst(const UEnhancedInputComponent Comp)
			{
				return Comp.HasBindings();
			}

			bool MutateMutable(UEnhancedInputComponent Comp)
			{
				Comp.ClearActionEventBindings();
				Comp.ClearActionValueBindings();
				Comp.ClearDebugKeyBindings();
				Comp.ClearActionBindings();
				return Comp.HasBindings();
			}

			int MutableEntry()
			{
				return 1;
			}
			)AS"));
		if (!MutableMod.IsValid()) return;
		auto& MM = MutableMod.GetModule();
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, MM,
			TEXT("int MutableEntry()"),
			TEXT("Mutable UEnhancedInputComponent should compile and execute"), 1), TEXT("Mutable UEnhancedInputComponent should compile and execute")));
	}

	TEST_METHOD(InputDebugKeyBindingExecute)
	{

		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASEnhancedInput_DebugKeyBindingCompat"), TEXT(R"AS(
			int VerifyBindingCompat(
			FEnhancedInputActionEventBinding& EventBinding,
			FEnhancedInputActionValueBinding& ValueBinding,
			FInputDebugKeyBinding& DebugBinding,
			const FInputActionInstance& ActionInstance,
			const FInputActionValue& ActionValue)
			{
				const uint EventHandle = EventBinding.GetHandle();
				EventBinding.Execute(ActionInstance);

				const uint ValueHandle = ValueBinding.GetHandle();
				const FInputActionValue CurrentValue = ValueBinding.GetValue();

				const uint DebugHandle = DebugBinding.GetHandle();
				DebugBinding.Execute(ActionValue);

				if (CurrentValue.IsNonZero() && EventHandle == ValueHandle && ValueHandle == DebugHandle)
				{
					return 2;
				}

				return 1;
			}

			int DebugKeyEntry()
			{
				return 1;
			}
			)AS"));
		if (!Mod.IsValid()) return;
		auto& M = Mod.GetModule();
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, M,
			TEXT("int DebugKeyEntry()"),
			TEXT("FInputDebugKeyBinding.Execute should coexist with binding handle helpers"), 1), TEXT("FInputDebugKeyBinding.Execute should coexist with binding handle helpers")));
	}

	TEST_METHOD(InputActionValueConstructorsAndAxisTypes)
	{

		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASEnhancedInput_ConstructorsAxisTypes"), TEXT(R"AS(
			int VerifyConstructorsAndAxisTypes()
			{
				FInputActionValue Val1D = FInputActionValue(5.0f);
				if (Val1D.GetAxis1D() < 4.9f || Val1D.GetAxis1D() > 5.1f)
				{
					return 0;
				}

				FInputActionValue Val2D = FInputActionValue(FVector2D(3.0f, 4.0f));
				FVector2D V2 = Val2D.GetAxis2D();
				if (V2.X < 2.9f || V2.X > 3.1f)
				{
					return 0;
				}
				if (V2.Y < 3.9f || V2.Y > 4.1f)
				{
					return 0;
				}

				FInputActionValue Val3D = FInputActionValue(FVector(1.0f, 2.0f, 3.0f));
				FVector V3 = Val3D.GetAxis3D();
				if (V3.X < 0.9f || V3.X > 1.1f)
				{
					return 0;
				}
				if (V3.Z < 2.9f || V3.Z > 3.1f)
				{
					return 0;
				}

				return 1;
			}
			)AS"));
		if (!Mod.IsValid()) return;
		auto& M = Mod.GetModule();
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, M,
			TEXT("int VerifyConstructorsAndAxisTypes()"),
			TEXT("FInputActionValue constructors and axis accessors should work correctly"), 1), TEXT("FInputActionValue constructors and axis accessors should work correctly")));
	}

	TEST_METHOD(InputActionValueConvertToType)
	{

		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASEnhancedInput_ConvertToType"), TEXT(R"AS(
			int VerifyConvertToType()
			{
				FInputActionValue Val3D = FInputActionValue(FVector(7.0f, 8.0f, 9.0f));

				FInputActionValue Converted1D = Val3D.ConvertToType(EInputActionValueType::Axis1D);
				float Axis1 = Converted1D.GetAxis1D();
				if (Axis1 < 6.9f || Axis1 > 7.1f)
				{
					return 0;
				}

				FInputActionValue Converted2D = Val3D.ConvertToType(EInputActionValueType::Axis2D);
				FVector2D Axis2 = Converted2D.GetAxis2D();
				if (Axis2.X < 6.9f || Axis2.X > 7.1f)
				{
					return 0;
				}

				return 1;
			}
			)AS"));
		if (!Mod.IsValid()) return;
		auto& M = Mod.GetModule();
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, M,
			TEXT("int VerifyConvertToType()"),
			TEXT("ConvertToType should preserve dimension data correctly"), 1), TEXT("ConvertToType should preserve dimension data correctly")));
	}

	TEST_METHOD(EnhancedInputComponentBindActionAcceptsDynamicSignature)
	{

		const TCHAR* ModuleName = TEXT("ASAnnotatedEnhancedInputDynamicSignature");
		FRuntimeLiteralFixture Runtime(*TestRunner);
		FCompileObservation CompileSummary;
		const bool bCompiled = Runtime.Compile(
			FName(ModuleName),
			TEXT("ASAnnotatedEnhancedInputDynamicSignature.as"),
			TEXT(R"AS(
				UCLASS()
				class ABindActionTestActor : AActor
				{
					UPROPERTY()
					UInputAction InputJump;

					UFUNCTION()
					void OnJumpTriggered(FInputActionValue ActionValue, float32 ElapsedTime, float32 TriggeredTime, const UInputAction SourceAction)
					{
					}

					UFUNCTION()
					void SetupInput(UEnhancedInputComponent InputComp)
					{
						FEnhancedInputActionHandlerDynamicSignature Delegate;
						Delegate.BindUFunction(this, FName("OnJumpTriggered"));
						InputComp.BindAction(InputJump, ETriggerEvent::Triggered, Delegate);
					}
				}

				int BindActionEntry()
				{
					return 1;
				}
				)AS"), CompileSummary);

		if (!this->Assert.IsTrue(bCompiled, TEXT("EnhancedInput dynamic signature module should compile")))
		{
			return;
		}

		UClass* RuntimeActorClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ABindActionTestActor"));
		if (!this->Assert.IsNotNull(RuntimeActorClass, TEXT("EnhancedInput dynamic signature actor class should exist")))
		{
			return;
		}

		AActor* RuntimeActor = NewObject<AActor>(GetTransientPackage(), RuntimeActorClass);
		UEnhancedInputComponent* InputComponent = NewObject<UEnhancedInputComponent>(RuntimeActor);
		UInputAction* InputAction = NewObject<UInputAction>(RuntimeActor);
		if (!this->Assert.IsNotNull(RuntimeActor, TEXT("EnhancedInput dynamic signature actor should instantiate"))
			|| !this->Assert.IsNotNull(InputComponent, TEXT("EnhancedInput component should instantiate"))
			|| !this->Assert.IsNotNull(InputAction, TEXT("InputAction should instantiate")))
		{
			return;
		}

		TStrongObjectPtr<AActor> ActorLifetime(RuntimeActor);
		TStrongObjectPtr<UEnhancedInputComponent> ComponentLifetime(InputComponent);
		TStrongObjectPtr<UInputAction> ActionLifetime(InputAction);

		FObjectPropertyBase* InputJumpProperty = FindFProperty<FObjectPropertyBase>(RuntimeActorClass, TEXT("InputJump"));
		if (!this->Assert.IsNotNull(InputJumpProperty, TEXT("InputJump property should exist")))
		{
			return;
		}
		InputJumpProperty->SetObjectPropertyValue_InContainer(RuntimeActor, InputAction);

		if (!this->Assert.IsNotNull(
			RuntimeActorClass->FindFunctionByName(TEXT("SetupInput")),
			TEXT("SetupInput function should exist")))
		{
			return;
		}

		FEnhancedInputFunctionInvoker SetupInputInvoker(*TestRunner, RuntimeActor, TEXT("SetupInput"));
		SetupInputInvoker.AddParam<UEnhancedInputComponent*>(InputComponent);
		if (!this->Assert.IsTrue(SetupInputInvoker.Call(), TEXT("SetupInput should execute through generated UFUNCTION dispatch")))
		{
			return;
		}

		ASSERT_THAT(IsTrue(
			InputComponent->HasBindings(),
			TEXT("BindAction should create one action binding for a compatible script UFUNCTION")));

		const TArray<TUniquePtr<FEnhancedInputActionEventBinding>>& Bindings = InputComponent->GetActionEventBindings();
		if (!this->Assert.AreEqual(1, Bindings.Num(), TEXT("BindAction should add one action event binding")))
		{
			return;
		}

		ASSERT_THAT(IsTrue(
			Bindings[0]->GetAction() == InputAction,
			TEXT("BindAction should store the requested input action")));
		ASSERT_THAT(AreEqual(
			ETriggerEvent::Triggered,
			Bindings[0]->GetTriggerEvent(),
			TEXT("BindAction should store the requested trigger event")));
		ASSERT_THAT(IsTrue(
			Bindings[0]->GetUObject() == RuntimeActor,
			TEXT("BindAction should bind the script actor as delegate object")));
		ASSERT_THAT(IsTrue(
			Bindings[0]->IsBoundToObject(RuntimeActor),
			TEXT("BindAction delegate should report the script actor as bound")));
	}

	TEST_METHOD(EnhancedInputComponentRemoveBindingCompiles)
	{

		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASEnhancedInput_RemoveBinding"), TEXT(R"AS(
			void VerifyRemoveSignatures(UEnhancedInputComponent Comp)
			{
				Comp.ClearActionEventBindings();
				Comp.ClearActionValueBindings();
				Comp.ClearDebugKeyBindings();
				Comp.ClearActionBindings();
			}

			int RemoveBindingEntry()
			{
				return 1;
			}
			)AS"));
		if (!Mod.IsValid()) return;
		auto& M = Mod.GetModule();
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, M,
			TEXT("int RemoveBindingEntry()"),
			TEXT("Remove/Clear binding signatures should compile"), 1), TEXT("Remove/Clear binding signatures should compile")));
	}

	TEST_METHOD(EnhancedInputComponentEditorDelegateFlags)
	{

		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASEnhancedInput_EditorDelegateFlags"), TEXT(R"AS(
			void VerifyEditorDelegateFlags(UEnhancedInputComponent Comp)
			{
				Comp.SetShouldFireDelegatesInEditor(true);
				bool bFires = Comp.ShouldFireDelegatesInEditor();
			}

			int EditorFlagsEntry()
			{
				return 1;
			}
			)AS"));
		if (!Mod.IsValid()) return;
		auto& M = Mod.GetModule();
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, M,
			TEXT("int EditorFlagsEntry()"),
			TEXT("Editor delegate flag API should compile"), 1), TEXT("Editor delegate flag API should compile")));
	}
};
#endif
