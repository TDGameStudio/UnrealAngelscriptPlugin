#include "CQTest.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeTestPropertyPaths.h"
#include "RuntimeStructMemberTestAccess.h"
#include "Components/ActorTestSpawner.h"
#include "Components/ActorComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "UObject/Class.h"
#include "UObject/UnrealType.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "Components/InputComponent.h"
#include "EnhancedInputComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputTriggers.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
using namespace AngelscriptPreprocessorTestUtils;
using namespace AngelscriptTestPropertyPaths;
using namespace AngelscriptStructMemberAccess;

TEST_CLASS_WITH_FLAGS(InputActorCoverage, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
template <typename PropertyType, typename ValueType>
bool GetByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, ValueType& OutValue)
{
	FPropertyBindingPathIndirection Leaf;
	if (!ResolvePathOnObject(Test, Object, Path, Leaf))
	{
		return false;
	}

	const PropertyType* Typed = CastField<const PropertyType>(Leaf.GetProperty());
	if (!Test.TestNotNull(
			*FString::Printf(TEXT("Property '%.*s' should be %s"), Path.Len(), Path.GetData(), *PropertyType::StaticClass()->GetName()),
			Typed))
	{
		return false;
	}

	OutValue = Typed->GetPropertyValue(Leaf.GetPropertyAddress());
	return true;
}

    static UClass* CompileInputActorFixture(FAutomationTestBase& Test, FRuntimeLiteralFixture& Runtime,
        FName OriginalModuleName, const FString& Filename, const FString& Source, FName ExpectedClass)
    {
        FCompileObservation Observation;
        const bool Ready = Runtime.Compile(*FPaths::GetBaseFilename(Filename), Filename, Source, Observation);
        if (!Test.TestTrue(*FString::Printf(TEXT("Test module %s should compile"), *OriginalModuleName.ToString()), Ready)) return nullptr;
        UClass* Class = Runtime.CompiledOwner->FindScriptClass(*ExpectedClass.ToString());
        Test.TestNotNull(*FString::Printf(TEXT("Test class %s should be generated"), *ExpectedClass.ToString()), Class);
        return Class;
    }
    struct FFunctionInvoker : AngelscriptBoundValueTest::FBoundValueUFunctionInvoker
    {
        FAutomationTestBase& Test;
        bool bObjectArgumentsValid=true;
        bool IsValid() const { return bObjectArgumentsValid && FBoundValueUFunctionInvoker::IsValid(); }
        bool Call() { return bObjectArgumentsValid && FBoundValueUFunctionInvoker::Call(); }
        FFunctionInvoker(FAutomationTestBase& InTest, UObject* Actor, FName Name)
            : FBoundValueUFunctionInvoker(InTest, Actor, *Name.ToString()), Test(InTest) {}
        template<typename T> void AddParam(T Value)
        {
            static_assert(std::is_pointer_v<T> && std::is_base_of_v<UObject, std::remove_pointer_t<T>>);
            if (!bObjectArgumentsValid) return;
            FProperty* Property=nullptr; void* Storage=nullptr;
            if (!AddParamSlot(Property, Storage)) { bObjectArgumentsValid=false; return; }
            auto* ObjectProperty=CastField<FObjectPropertyBase>(Property);
            if (!Test.TestNotNull(TEXT("Input argument must be a reflected UObject slot"), ObjectProperty)) { bObjectArgumentsValid=false; return; }
            if (!Test.TestTrue(TEXT("Input argument must match its reflected class"), !Value || Value->IsA(ObjectProperty->PropertyClass))) { bObjectArgumentsValid=false; return; }
            ObjectProperty->SetObjectPropertyValue(Storage, Value);
        }
    };
	inline void BeginPlayActor(FAngelscriptEngine& Engine, AActor& Actor)
	{
		FAngelscriptEngineScope ActorScope(Engine, &Actor);

		if (!Actor.HasActorBegunPlay())
		{
			Actor.DispatchBeginPlay();
		}
	}

	template <typename ActorType = AActor>
	inline ActorType* SpawnScriptActor(
		FAutomationTestBase& Test,
		FActorTestSpawner& Spawner,
		UClass* ScriptClass,
		const FActorSpawnParameters& SpawnParameters = FActorSpawnParameters(),
		const FVector& Location = FVector::ZeroVector,
		const FRotator& Rotation = FRotator::ZeroRotator)
	{
		if (!Test.TestNotNull(TEXT("Test actor class should be valid for spawning"), ScriptClass))
		{
			return nullptr;
		}

		return &Spawner.SpawnActorAt<ActorType>(Location, Rotation, SpawnParameters, ScriptClass);
	}

	inline void TickWorld(FAngelscriptEngine& Engine, UWorld& World, float DeltaTime, int32 NumTicks)
	{
		for (int32 TickIndex = 0; TickIndex < NumTicks; ++TickIndex)
		{
			FAngelscriptEngineScope WorldScope(Engine);
			World.Tick(ELevelTick::LEVELTICK_All, DeltaTime);

			for (TActorIterator<AActor> ActorIt(&World); ActorIt; ++ActorIt)
			{
				if (AActor* Actor = *ActorIt)
				{
					FAngelscriptEngineScope ActorScope(Engine, Actor);
					Actor->Tick(DeltaTime);

					TArray<UActorComponent*> Components;
					Actor->GetComponents(Components);
					for (UActorComponent* Component : Components)
					{
						if (Component != nullptr && Component->IsRegistered() && Component->IsComponentTickEnabled())
						{
							FAngelscriptEngineScope ComponentScope(Engine, Component);
							Component->TickComponent(DeltaTime, ELevelTick::LEVELTICK_All, &Component->PrimaryComponentTick);
						}
					}
				}
			}
		}
	}

inline bool GetMapNumByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, int32& OutCount)
{
	FPropertyBindingPathIndirection Leaf;
	if (!ResolvePathOnObject(Test, Object, Path, Leaf))
	{
		return false;
	}

	const FMapProperty* MapProp = CastField<const FMapProperty>(Leaf.GetProperty());
	if (!Test.TestNotNull(
			*FString::Printf(TEXT("Property '%.*s' should be a TMap"), Path.Len(), Path.GetData()),
			MapProp))
	{
		return false;
	}

	FScriptMapHelper Helper(MapProp, Leaf.GetPropertyAddress());
	OutCount = Helper.Num();
	return true;
}

	TEST_METHOD(ActionBinding)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageInput_ActionBinding"));

		UClass* ScriptClass = CompileInputActorFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageInputAction.as"),
			TEXT(R"AS(
			UCLASS()
			class AActionBindingPawn : APawn
			{
				UPROPERTY()
				int JumpPressedCount = 0;

				UPROPERTY()
				int JumpReleasedCount = 0;

				UPROPERTY()
				int FireRepeatCount = 0;

				UPROPERTY()
				int SelectDoubleClickCount = 0;

				UFUNCTION()
				void SetupInput(UInputComponent PlayerInputComponent)
				{
					FInputActionHandlerDynamicSignature JumpPressedDelegate;
					JumpPressedDelegate.BindUFunction(this, FName("OnJumpPressed"));
					PlayerInputComponent.BindAction(FName("Jump"), EInputEvent::IE_Pressed, JumpPressedDelegate);

					FInputActionHandlerDynamicSignature JumpReleasedDelegate;
					JumpReleasedDelegate.BindUFunction(this, FName("OnJumpReleased"));
					PlayerInputComponent.BindAction(FName("Jump"), EInputEvent::IE_Released, JumpReleasedDelegate);

					FInputActionHandlerDynamicSignature FireRepeatDelegate;
					FireRepeatDelegate.BindUFunction(this, FName("OnFireRepeat"));
					PlayerInputComponent.BindAction(FName("Fire"), EInputEvent::IE_Repeat, FireRepeatDelegate);

					FInputActionHandlerDynamicSignature SelectDoubleClickDelegate;
					SelectDoubleClickDelegate.BindUFunction(this, FName("OnSelectDoubleClick"));
					PlayerInputComponent.BindAction(FName("Select"), EInputEvent::IE_DoubleClick, SelectDoubleClickDelegate);
				}

				UFUNCTION()
				void OnJumpPressed(FKey Key)
				{
					JumpPressedCount++;
				}

				UFUNCTION()
				void OnJumpReleased(FKey Key)
				{
					JumpReleasedCount++;
				}

				UFUNCTION()
				void OnFireRepeat(FKey Key)
				{
					FireRepeatCount++;
				}

				UFUNCTION()
				void OnSelectDoubleClick(FKey Key)
				{
					SelectDoubleClickCount++;
				}
			}
			)AS"),
			TEXT("AActionBindingPawn"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Action binding pawn class should compile")));
	}

	TEST_METHOD(AxisBinding)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageInput_AxisBinding"));

		UClass* ScriptClass = CompileInputActorFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageInputAxis.as"),
			TEXT(R"AS(
			UCLASS()
			class AAxisBindingPawn : APawn
			{
				UPROPERTY()
				float MoveForwardValue = 0.0f;

				UPROPERTY()
				float MoveRightValue = 0.0f;

				UPROPERTY()
				float LookUpValue = 0.0f;

				UPROPERTY()
				float TurnValue = 0.0f;

				UPROPERTY()
				int AxisCallCount = 0;

				UFUNCTION()
				void SetupInput(UInputComponent PlayerInputComponent)
				{
					FInputAxisHandlerDynamicSignature MoveForwardDelegate;
					MoveForwardDelegate.BindUFunction(this, FName("OnMoveForward"));
					PlayerInputComponent.BindAxis(FName("MoveForward"), MoveForwardDelegate);

					FInputAxisHandlerDynamicSignature MoveRightDelegate;
					MoveRightDelegate.BindUFunction(this, FName("OnMoveRight"));
					PlayerInputComponent.BindAxis(FName("MoveRight"), MoveRightDelegate);

					FInputAxisHandlerDynamicSignature LookUpDelegate;
					LookUpDelegate.BindUFunction(this, FName("OnLookUp"));
					PlayerInputComponent.BindAxis(FName("LookUp"), LookUpDelegate);

					FInputAxisHandlerDynamicSignature TurnDelegate;
					TurnDelegate.BindUFunction(this, FName("OnTurn"));
					PlayerInputComponent.BindAxis(FName("Turn"), TurnDelegate);
				}

				UFUNCTION()
				void OnMoveForward(float32 Value)
				{
					MoveForwardValue = Value;
					AxisCallCount++;
				}

				UFUNCTION()
				void OnMoveRight(float32 Value)
				{
					MoveRightValue = Value;
					AxisCallCount++;
				}

				UFUNCTION()
				void OnLookUp(float32 Value)
				{
					LookUpValue = Value;
					AxisCallCount++;
				}

				UFUNCTION()
				void OnTurn(float32 Value)
				{
					TurnValue = Value;
					AxisCallCount++;
				}
			}
			)AS"),
			TEXT("AAxisBindingPawn"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Axis binding pawn class should compile")));
	}

	TEST_METHOD(KeyDirectBinding)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageInput_KeyDirectBinding"));

		UClass* ScriptClass = CompileInputActorFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageInputKeyDirect.as"),
			TEXT(R"AS(
			UCLASS()
			class AKeyDirectBindingPawn : APawn
			{
				UPROPERTY()
				int SpaceKeyPressedCount = 0;

				UPROPERTY()
				int WKeyPressedCount = 0;

				UPROPERTY()
				int LeftMousePressedCount = 0;

				UPROPERTY()
				int RightMouseReleasedCount = 0;

				UFUNCTION()
				void SetupInput(UInputComponent PlayerInputComponent)
				{
					FInputActionHandlerDynamicSignature SpacePressedDelegate;
					SpacePressedDelegate.BindUFunction(this, FName("OnSpacePressed"));
					PlayerInputComponent.BindKey(EKeys::SpaceBar, EInputEvent::IE_Pressed, SpacePressedDelegate);

					FInputActionHandlerDynamicSignature WPressedDelegate;
					WPressedDelegate.BindUFunction(this, FName("OnWPressed"));
					PlayerInputComponent.BindKey(EKeys::W, EInputEvent::IE_Pressed, WPressedDelegate);

					FInputActionHandlerDynamicSignature LeftMousePressedDelegate;
					LeftMousePressedDelegate.BindUFunction(this, FName("OnLeftMousePressed"));
					PlayerInputComponent.BindKey(EKeys::LeftMouseButton, EInputEvent::IE_Pressed, LeftMousePressedDelegate);

					FInputActionHandlerDynamicSignature RightMouseReleasedDelegate;
					RightMouseReleasedDelegate.BindUFunction(this, FName("OnRightMouseReleased"));
					PlayerInputComponent.BindKey(EKeys::RightMouseButton, EInputEvent::IE_Released, RightMouseReleasedDelegate);
				}

				UFUNCTION()
				void OnSpacePressed(FKey Key)
				{
					SpaceKeyPressedCount++;
				}

				UFUNCTION()
				void OnWPressed(FKey Key)
				{
					WKeyPressedCount++;
				}

				UFUNCTION()
				void OnLeftMousePressed(FKey Key)
				{
					LeftMousePressedCount++;
				}

				UFUNCTION()
				void OnRightMouseReleased(FKey Key)
				{
					RightMouseReleasedCount++;
				}
			}
			)AS"),
			TEXT("AKeyDirectBindingPawn"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Key direct binding pawn class should compile")));
	}

	TEST_METHOD(InputBindingCollectionsVisibleAfterSetup)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageInput_BindingCollectionsVisible"));

		UClass* ScriptClass = CompileInputActorFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageInputBindingCollectionsVisible.as"),
			TEXT(R"AS(
			UCLASS()
			class AInputBindingVisibilityPawn : APawn
			{
				UPROPERTY()
				int SetupCallCount = 0;

				UFUNCTION()
				void SetupInput(UInputComponent PlayerInputComponent)
				{
					SetupCallCount++;

					FInputActionHandlerDynamicSignature JumpPressedDelegate;
					PlayerInputComponent.BindAction(FName("Jump"), EInputEvent::IE_Pressed, JumpPressedDelegate);

					FInputActionHandlerDynamicSignature JumpReleasedDelegate;
					PlayerInputComponent.BindAction(FName("Jump"), EInputEvent::IE_Released, JumpReleasedDelegate);

					FInputAxisHandlerDynamicSignature MoveForwardDelegate;
					PlayerInputComponent.BindAxis(FName("MoveForward"), MoveForwardDelegate);

					FInputAxisHandlerDynamicSignature TurnDelegate;
					PlayerInputComponent.BindAxis(FName("Turn"), TurnDelegate);

					FInputActionHandlerDynamicSignature SpacePressedDelegate;
					PlayerInputComponent.BindKey(EKeys::SpaceBar, EInputEvent::IE_Pressed, SpacePressedDelegate);

					FInputActionHandlerDynamicSignature LeftMouseReleasedDelegate;
					PlayerInputComponent.BindKey(EKeys::LeftMouseButton, EInputEvent::IE_Released, LeftMouseReleasedDelegate);
				}
			}
			)AS"),
			TEXT("AInputBindingVisibilityPawn"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Input binding visibility pawn class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		APawn* Pawn = SpawnScriptActor<APawn>(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Pawn, TEXT("Input binding visibility pawn should spawn")));
		if (Pawn == nullptr)
		{
			return;
		}

		UInputComponent* InputComponent = NewObject<UInputComponent>(Pawn, TEXT("CoverageInputComponent"));
		ASSERT_THAT(IsNotNull(InputComponent, TEXT("Input component should be created for setup")));
		if (InputComponent == nullptr)
		{
			return;
		}

		FFunctionInvoker SetupInvoker(*TestRunner, Pawn, FName(TEXT("SetupInput")));
		ASSERT_THAT(IsTrue(SetupInvoker.IsValid(), TEXT("SetupInput should be invokable")));
		SetupInvoker.AddParam<UInputComponent*>(InputComponent);
		ASSERT_THAT(IsTrue(SetupInvoker.Call(), TEXT("SetupInput should execute")));

		int32 SetupCallCount = 0;
		ASSERT_THAT(IsTrue(GetByPath<FIntProperty, int32>(*TestRunner, Pawn, TEXT("SetupCallCount"), SetupCallCount), TEXT("SetupCallCount should be readable")));
		ASSERT_THAT(AreEqual(1, SetupCallCount, TEXT("SetupInput should run exactly once")));

		ASSERT_THAT(AreEqual(2, InputComponent->GetNumActionBindings(), TEXT("BindAction should add pressed and released action bindings")));
		ASSERT_THAT(AreEqual(2, InputComponent->AxisBindings.Num(), TEXT("BindAxis should add two axis bindings")));
		ASSERT_THAT(AreEqual(2, InputComponent->KeyBindings.Num(), TEXT("BindKey should add two key bindings")));
		ASSERT_THAT(IsTrue(InputComponent->HasBindings(), TEXT("InputComponent should report bindings after AS setup")));

		const FInputActionBinding& JumpPressedBinding = InputComponent->GetActionBinding(0);
		const FInputActionBinding& JumpReleasedBinding = InputComponent->GetActionBinding(1);
		ASSERT_THAT(AreEqual(FName(TEXT("Jump")), JumpPressedBinding.GetActionName(), TEXT("First action binding should keep the Jump action name")));
		ASSERT_THAT(AreEqual(static_cast<int32>(EInputEvent::IE_Pressed), static_cast<int32>(JumpPressedBinding.KeyEvent.GetValue()), TEXT("First action binding should keep EInputEvent::IE_Pressed")));
		ASSERT_THAT(AreEqual(FName(TEXT("Jump")), JumpReleasedBinding.GetActionName(), TEXT("Second action binding should keep the Jump action name")));
		ASSERT_THAT(AreEqual(static_cast<int32>(EInputEvent::IE_Released), static_cast<int32>(JumpReleasedBinding.KeyEvent.GetValue()), TEXT("Second action binding should keep EInputEvent::IE_Released")));

		ASSERT_THAT(AreEqual(FName(TEXT("MoveForward")), InputComponent->AxisBindings[0].AxisName, TEXT("First axis binding should keep MoveForward")));
		ASSERT_THAT(AreEqual(FName(TEXT("Turn")), InputComponent->AxisBindings[1].AxisName, TEXT("Second axis binding should keep Turn")));
		ASSERT_THAT(AreEqual(EKeys::SpaceBar, InputComponent->KeyBindings[0].Chord.Key, TEXT("First key binding should keep SpaceBar")));
		ASSERT_THAT(AreEqual(static_cast<int32>(EInputEvent::IE_Pressed), static_cast<int32>(InputComponent->KeyBindings[0].KeyEvent.GetValue()), TEXT("SpaceBar binding should keep EInputEvent::IE_Pressed")));
		ASSERT_THAT(AreEqual(EKeys::LeftMouseButton, InputComponent->KeyBindings[1].Chord.Key, TEXT("Second key binding should keep LeftMouseButton")));
		ASSERT_THAT(AreEqual(static_cast<int32>(EInputEvent::IE_Released), static_cast<int32>(InputComponent->KeyBindings[1].KeyEvent.GetValue()), TEXT("LeftMouseButton binding should keep EInputEvent::IE_Released")));
	}

	TEST_METHOD(KeyboardKeys)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageInput_KeyboardKeys"));

		UClass* ScriptClass = CompileInputActorFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageInputKeyboard.as"),
			TEXT(R"AS(
			UCLASS()
			class AKeyboardInputPawn : APawn
			{
				UFUNCTION()
				void SetupInput(UInputComponent PlayerInputComponent)
				{
					BindPressedKey(PlayerInputComponent, EKeys::W, FName("OnW"));
					BindPressedKey(PlayerInputComponent, EKeys::A, FName("OnA"));
					BindPressedKey(PlayerInputComponent, EKeys::S, FName("OnS"));
					BindPressedKey(PlayerInputComponent, EKeys::D, FName("OnD"));

					BindPressedKey(PlayerInputComponent, EKeys::SpaceBar, FName("OnSpace"));
					BindPressedKey(PlayerInputComponent, EKeys::LeftShift, FName("OnShift"));
					BindPressedKey(PlayerInputComponent, EKeys::LeftControl, FName("OnCtrl"));
					BindPressedKey(PlayerInputComponent, EKeys::LeftAlt, FName("OnAlt"));

					BindPressedKey(PlayerInputComponent, EKeys::Tab, FName("OnTab"));
					BindPressedKey(PlayerInputComponent, EKeys::Escape, FName("OnEscape"));
					BindPressedKey(PlayerInputComponent, EKeys::Enter, FName("OnEnter"));

					BindPressedKey(PlayerInputComponent, EKeys::One, FName("OnOne"));
					BindPressedKey(PlayerInputComponent, EKeys::Two, FName("OnTwo"));
					BindPressedKey(PlayerInputComponent, EKeys::Nine, FName("OnNine"));

					BindPressedKey(PlayerInputComponent, EKeys::F1, FName("OnF1"));
					BindPressedKey(PlayerInputComponent, EKeys::F12, FName("OnF12"));
				}

				UFUNCTION()
				void BindPressedKey(UInputComponent PlayerInputComponent, FKey Key, FName FunctionName)
				{
					FInputActionHandlerDynamicSignature Delegate;
					Delegate.BindUFunction(this, FunctionName);
					PlayerInputComponent.BindKey(Key, EInputEvent::IE_Pressed, Delegate);
				}

				UFUNCTION()
				void OnW(FKey Key)
				{
				}

				UFUNCTION()
				void OnA(FKey Key)
				{
				}

				UFUNCTION()
				void OnS(FKey Key)
				{
				}

				UFUNCTION()
				void OnD(FKey Key)
				{
				}

				UFUNCTION()
				void OnSpace(FKey Key)
				{
				}

				UFUNCTION()
				void OnShift(FKey Key)
				{
				}

				UFUNCTION()
				void OnCtrl(FKey Key)
				{
				}

				UFUNCTION()
				void OnAlt(FKey Key)
				{
				}

				UFUNCTION()
				void OnTab(FKey Key)
				{
				}

				UFUNCTION()
				void OnEscape(FKey Key)
				{
				}

				UFUNCTION()
				void OnEnter(FKey Key)
				{
				}

				UFUNCTION()
				void OnOne(FKey Key)
				{
				}

				UFUNCTION()
				void OnTwo(FKey Key)
				{
				}

				UFUNCTION()
				void OnNine(FKey Key)
				{
				}

				UFUNCTION()
				void OnF1(FKey Key)
				{
				}

				UFUNCTION()
				void OnF12(FKey Key)
				{
				}
			}
			)AS"),
			TEXT("AKeyboardInputPawn"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Keyboard keys pawn class should compile")));
	}

	TEST_METHOD(MouseInput)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageInput_MouseInput"));

		UClass* ScriptClass = CompileInputActorFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageInputMouse.as"),
			TEXT(R"AS(
			UCLASS()
			class AMouseInputPawn : APawn
			{
				UPROPERTY()
				float MouseXValue = 0.0f;

				UPROPERTY()
				float MouseYValue = 0.0f;

				UFUNCTION()
				void SetupInput(UInputComponent PlayerInputComponent)
				{
					BindPressedKey(PlayerInputComponent, EKeys::LeftMouseButton, FName("OnLeftMouse"));
					BindPressedKey(PlayerInputComponent, EKeys::RightMouseButton, FName("OnRightMouse"));
					BindPressedKey(PlayerInputComponent, EKeys::MiddleMouseButton, FName("OnMiddleMouse"));
					BindPressedKey(PlayerInputComponent, EKeys::ThumbMouseButton, FName("OnThumbMouse"));
					BindPressedKey(PlayerInputComponent, EKeys::ThumbMouseButton2, FName("OnThumbMouse2"));
					BindPressedKey(PlayerInputComponent, EKeys::MouseScrollUp, FName("OnScrollUp"));
					BindPressedKey(PlayerInputComponent, EKeys::MouseScrollDown, FName("OnScrollDown"));
					BindAxisName(PlayerInputComponent, FName("MouseX"), FName("OnMouseX"));
					BindAxisName(PlayerInputComponent, FName("MouseY"), FName("OnMouseY"));
				}

				UFUNCTION()
				void BindPressedKey(UInputComponent PlayerInputComponent, FKey Key, FName FunctionName)
				{
					FInputActionHandlerDynamicSignature Delegate;
					Delegate.BindUFunction(this, FunctionName);
					PlayerInputComponent.BindKey(Key, EInputEvent::IE_Pressed, Delegate);
				}

				UFUNCTION()
				void BindAxisName(UInputComponent PlayerInputComponent, FName AxisName, FName FunctionName)
				{
					FInputAxisHandlerDynamicSignature Delegate;
					Delegate.BindUFunction(this, FunctionName);
					PlayerInputComponent.BindAxis(AxisName, Delegate);
				}

				UFUNCTION()
				void OnLeftMouse(FKey Key)
				{
				}

				UFUNCTION()
				void OnRightMouse(FKey Key)
				{
				}

				UFUNCTION()
				void OnMiddleMouse(FKey Key)
				{
				}

				UFUNCTION()
				void OnThumbMouse(FKey Key)
				{
				}

				UFUNCTION()
				void OnThumbMouse2(FKey Key)
				{
				}

				UFUNCTION()
				void OnScrollUp(FKey Key)
				{
				}

				UFUNCTION()
				void OnScrollDown(FKey Key)
				{
				}

				UFUNCTION()
				void OnMouseX(float32 Value)
				{
					MouseXValue = Value;
				}

				UFUNCTION()
				void OnMouseY(float32 Value)
				{
					MouseYValue = Value;
				}
			}
			)AS"),
			TEXT("AMouseInputPawn"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Mouse input pawn class should compile")));
	}

	TEST_METHOD(GamepadInput)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageInput_GamepadInput"));

		UClass* ScriptClass = CompileInputActorFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageInputGamepad.as"),
			TEXT(R"AS(
			UCLASS()
			class AGamepadInputPawn : APawn
			{
				UPROPERTY()
				float LeftStickXValue = 0.0f;

				UPROPERTY()
				float LeftStickYValue = 0.0f;

				UPROPERTY()
				float RightStickXValue = 0.0f;

				UPROPERTY()
				float RightStickYValue = 0.0f;

				UFUNCTION()
				void SetupInput(UInputComponent PlayerInputComponent)
				{
					BindPressedKey(PlayerInputComponent, EKeys::Gamepad_FaceButton_Bottom, FName("OnFaceBottom"));
					BindPressedKey(PlayerInputComponent, EKeys::Gamepad_FaceButton_Right, FName("OnFaceRight"));
					BindPressedKey(PlayerInputComponent, EKeys::Gamepad_FaceButton_Left, FName("OnFaceLeft"));
					BindPressedKey(PlayerInputComponent, EKeys::Gamepad_FaceButton_Top, FName("OnFaceTop"));
					BindPressedKey(PlayerInputComponent, EKeys::Gamepad_LeftShoulder, FName("OnLeftShoulder"));
					BindPressedKey(PlayerInputComponent, EKeys::Gamepad_RightShoulder, FName("OnRightShoulder"));
					BindPressedKey(PlayerInputComponent, EKeys::Gamepad_LeftTrigger, FName("OnLeftTrigger"));
					BindPressedKey(PlayerInputComponent, EKeys::Gamepad_RightTrigger, FName("OnRightTrigger"));
					BindPressedKey(PlayerInputComponent, EKeys::Gamepad_DPad_Up, FName("OnDPadUp"));
					BindPressedKey(PlayerInputComponent, EKeys::Gamepad_DPad_Down, FName("OnDPadDown"));
					BindPressedKey(PlayerInputComponent, EKeys::Gamepad_DPad_Left, FName("OnDPadLeft"));
					BindPressedKey(PlayerInputComponent, EKeys::Gamepad_DPad_Right, FName("OnDPadRight"));
					BindPressedKey(PlayerInputComponent, EKeys::Gamepad_Special_Left, FName("OnSpecialLeft"));
					BindPressedKey(PlayerInputComponent, EKeys::Gamepad_Special_Right, FName("OnSpecialRight"));
					BindAxisName(PlayerInputComponent, FName("Gamepad_LeftX"), FName("OnLeftStickX"));
					BindAxisName(PlayerInputComponent, FName("Gamepad_LeftY"), FName("OnLeftStickY"));
					BindAxisName(PlayerInputComponent, FName("Gamepad_RightX"), FName("OnRightStickX"));
					BindAxisName(PlayerInputComponent, FName("Gamepad_RightY"), FName("OnRightStickY"));
				}

				UFUNCTION()
				void BindPressedKey(UInputComponent PlayerInputComponent, FKey Key, FName FunctionName)
				{
					FInputActionHandlerDynamicSignature Delegate;
					Delegate.BindUFunction(this, FunctionName);
					PlayerInputComponent.BindKey(Key, EInputEvent::IE_Pressed, Delegate);
				}

				UFUNCTION()
				void BindAxisName(UInputComponent PlayerInputComponent, FName AxisName, FName FunctionName)
				{
					FInputAxisHandlerDynamicSignature Delegate;
					Delegate.BindUFunction(this, FunctionName);
					PlayerInputComponent.BindAxis(AxisName, Delegate);
				}

				UFUNCTION()
				void OnFaceBottom(FKey Key)
				{
				}

				UFUNCTION()
				void OnFaceRight(FKey Key)
				{
				}

				UFUNCTION()
				void OnFaceLeft(FKey Key)
				{
				}

				UFUNCTION()
				void OnFaceTop(FKey Key)
				{
				}

				UFUNCTION()
				void OnLeftShoulder(FKey Key)
				{
				}

				UFUNCTION()
				void OnRightShoulder(FKey Key)
				{
				}

				UFUNCTION()
				void OnLeftTrigger(FKey Key)
				{
				}

				UFUNCTION()
				void OnRightTrigger(FKey Key)
				{
				}

				UFUNCTION()
				void OnDPadUp(FKey Key)
				{
				}

				UFUNCTION()
				void OnDPadDown(FKey Key)
				{
				}

				UFUNCTION()
				void OnDPadLeft(FKey Key)
				{
				}

				UFUNCTION()
				void OnDPadRight(FKey Key)
				{
				}

				UFUNCTION()
				void OnSpecialLeft(FKey Key)
				{
				}

				UFUNCTION()
				void OnSpecialRight(FKey Key)
				{
				}

				UFUNCTION()
				void OnLeftStickX(float32 Value)
				{
					LeftStickXValue = Value;
				}

				UFUNCTION()
				void OnLeftStickY(float32 Value)
				{
					LeftStickYValue = Value;
				}

				UFUNCTION()
				void OnRightStickX(float32 Value)
				{
					RightStickXValue = Value;
				}

				UFUNCTION()
				void OnRightStickY(float32 Value)
				{
					RightStickYValue = Value;
				}
			}
			)AS"),
			TEXT("AGamepadInputPawn"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Gamepad input pawn class should compile")));
	}

	TEST_METHOD(EnhancedInputComponentBindingEventsAndRemoval)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageInput_EnhancedComponentBinding"));

		const FString ScriptSource = TEXT(R"AS(
			UCLASS()
			class AEnhancedInputCoverageActor : AActor
			{
				UPROPERTY()
				UInputAction Action;

				UPROPERTY()
				int StartedCount = 0;

				UPROPERTY()
				bool bBindingsAdded = false;

				UPROPERTY()
				bool bActionValueBindingAdded = false;

				UPROPERTY()
				bool bDebugBindingAdded = false;

				UPROPERTY()
				bool bClearRemovedBindings = false;

				UFUNCTION()
				void OnAction(FInputActionValue ActionValue, float32 ElapsedTime, float32 TriggeredTime, const UInputAction SourceAction)
				{
					StartedCount += 1;
				}

				UFUNCTION()
				void OnDebug(FKey Key, FInputActionValue ActionValue)
				{
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Action = Cast<UInputAction>(NewObject(this, UInputAction::StaticClass(), FName("CoverageAction"), true));
					UEnhancedInputComponent EnhancedComponent = Cast<UEnhancedInputComponent>(NewObject(this, UEnhancedInputComponent::StaticClass(), FName("CoverageEnhancedInputComponent"), true));
					if (Action == nullptr || EnhancedComponent == nullptr)
						return;

					FEnhancedInputActionHandlerDynamicSignature StartedDelegate;
					StartedDelegate.BindUFunction(this, FName("OnAction"));
					EnhancedComponent.BindAction(Action, ETriggerEvent::Started, StartedDelegate);
					EnhancedComponent.BindAction(Action, ETriggerEvent::Ongoing, StartedDelegate);
					EnhancedComponent.BindAction(Action, ETriggerEvent::Triggered, StartedDelegate);
					EnhancedComponent.BindAction(Action, ETriggerEvent::Completed, StartedDelegate);
					EnhancedComponent.BindAction(Action, ETriggerEvent::Canceled, StartedDelegate);
					bBindingsAdded = EnhancedComponent.HasBindings();

					EnhancedComponent.BindActionValue(Action);
					bActionValueBindingAdded = EnhancedComponent.HasBindings();

					FInputDebugKeyHandlerDynamicSignature DebugDelegate;
					DebugDelegate.BindUFunction(this, FName("OnDebug"));
					EnhancedComponent.BindDebugKey(FInputChord(EKeys::SpaceBar), EInputEvent::IE_Pressed, DebugDelegate, true);
					bDebugBindingAdded = EnhancedComponent.HasBindings();

					EnhancedComponent.ClearActionEventBindings();
					EnhancedComponent.ClearActionValueBindings();
					EnhancedComponent.ClearDebugKeyBindings();
					bClearRemovedBindings = !EnhancedComponent.HasBindings();
				}
			}
			)AS");

		UClass* ScriptClass = CompileInputActorFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageInputEnhancedComponentBinding.as"),
			ScriptSource,
			TEXT("AEnhancedInputCoverageActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Enhanced Input component binding actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Enhanced Input component binding actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bBindingsAdded"), true,
			TEXT("BindAction should add event bindings for all ETriggerEvent values"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bActionValueBindingAdded"), true,
			TEXT("BindActionValue should add a value binding"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bDebugBindingAdded"), true,
			TEXT("BindDebugKey should add a debug key binding"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bClearRemovedBindings"), true,
			TEXT("Enhanced Input clear helpers should remove AS-created bindings"))));
	}

	TEST_METHOD(AdvancedInputComponentBindingCollections)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageInput_AdvancedBindingCollections"));

		UClass* ScriptClass = CompileInputActorFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageInputAdvancedBindingCollections.as"),
			TEXT(R"AS(
			UCLASS()
			class AAdvancedInputBindingPawn : APawn
			{
				UPROPERTY()
				int SetupCallCount = 0;

				UFUNCTION()
				void SetupInput(UInputComponent PlayerInputComponent)
				{
					SetupCallCount++;

					FInputActionHandlerDynamicSignature ChordDelegate;
					PlayerInputComponent.BindChord(FInputChord(EKeys::LeftMouseButton, true, false, false, false), EInputEvent::IE_Pressed, ChordDelegate);

					FInputAxisHandlerDynamicSignature AxisKeyDelegate;
					PlayerInputComponent.BindAxisKey(FName("MouseX"), AxisKeyDelegate);

					FInputVectorAxisHandlerDynamicSignature VectorAxisDelegate;
					PlayerInputComponent.BindVectorAxis(EKeys::Tilt, VectorAxisDelegate);
				}
			}
			)AS"),
			TEXT("AAdvancedInputBindingPawn"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("advanced input binding pawn class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		APawn* Pawn = SpawnScriptActor<APawn>(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Pawn, TEXT("advanced input binding pawn should spawn")));
		if (Pawn == nullptr)
		{
			return;
		}

		UInputComponent* InputComponent = NewObject<UInputComponent>(Pawn, TEXT("AdvancedCoverageInputComponent"));
		ASSERT_THAT(IsNotNull(InputComponent, TEXT("input component should be created for advanced binding setup")));
		if (InputComponent == nullptr)
		{
			return;
		}

		FFunctionInvoker SetupInvoker(*TestRunner, Pawn, FName(TEXT("SetupInput")));
		ASSERT_THAT(IsTrue(SetupInvoker.IsValid(), TEXT("advanced SetupInput should be invokable")));
		if (!SetupInvoker.IsValid())
		{
			return;
		}
		SetupInvoker.AddParam<UInputComponent*>(InputComponent);
		ASSERT_THAT(IsTrue(SetupInvoker.Call(), TEXT("advanced SetupInput should execute")));

		int32 SetupCallCount = 0;
		ASSERT_THAT(IsTrue(GetByPath<FIntProperty, int32>(*TestRunner, Pawn, TEXT("SetupCallCount"), SetupCallCount), TEXT("advanced SetupCallCount should be readable")));
		ASSERT_THAT(AreEqual(1, SetupCallCount, TEXT("advanced SetupInput should run exactly once")));

		ASSERT_THAT(AreEqual(1, InputComponent->KeyBindings.Num(), TEXT("BindChord should add one key binding")));
		ASSERT_THAT(AreEqual(1, InputComponent->AxisKeyBindings.Num(), TEXT("BindAxisKey should add one axis-key binding")));
		ASSERT_THAT(AreEqual(1, InputComponent->VectorAxisBindings.Num(), TEXT("BindVectorAxis should add one vector-axis binding")));
		ASSERT_THAT(IsTrue(InputComponent->HasBindings(), TEXT("InputComponent should report advanced AS bindings")));
		if (InputComponent->KeyBindings.Num() != 1 || InputComponent->AxisKeyBindings.Num() != 1 || InputComponent->VectorAxisBindings.Num() != 1)
		{
			return;
		}

		ASSERT_THAT(AreEqual(EKeys::LeftMouseButton, InputComponent->KeyBindings[0].Chord.Key, TEXT("BindChord should keep the mouse key")));
		ASSERT_THAT(IsTrue(InputComponent->KeyBindings[0].Chord.bShift, TEXT("BindChord should keep the shift modifier")));
		ASSERT_THAT(AreEqual(static_cast<int32>(EInputEvent::IE_Pressed), static_cast<int32>(InputComponent->KeyBindings[0].KeyEvent.GetValue()), TEXT("BindChord should keep EInputEvent::IE_Pressed")));
		ASSERT_THAT(AreEqual(FName(TEXT("MouseX")), InputComponent->AxisKeyBindings[0].AxisKey.GetFName(), TEXT("BindAxisKey should keep MouseX")));
		ASSERT_THAT(AreEqual(EKeys::Tilt, InputComponent->VectorAxisBindings[0].AxisKey, TEXT("BindVectorAxis should keep Tilt")));
	}

	TEST_METHOD(EnhancedInputBindingHandlesAndRemoval)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageInput_EnhancedBindingHandles"));

		UClass* ScriptClass = CompileInputActorFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageInputEnhancedBindingHandles.as"),
			TEXT(R"AS(
			UCLASS()
			class AEnhancedInputBindingHandleActor : AActor
			{
				UPROPERTY()
				UInputAction Action;

				UPROPERTY()
				bool bSetupRan = false;

				UFUNCTION()
				void OnAction(FInputActionValue ActionValue, float32 ElapsedTime, float32 TriggeredTime, const UInputAction SourceAction)
				{
				}

				UFUNCTION()
				void OnDebug(FKey Key, FInputActionValue ActionValue)
				{
				}

				UFUNCTION()
				void SetupEnhancedInput(UEnhancedInputComponent EnhancedComponent)
				{
					if (Action == nullptr || EnhancedComponent == nullptr)
						return;

					FEnhancedInputActionHandlerDynamicSignature ActionDelegate;
					ActionDelegate.BindUFunction(this, FName("OnAction"));
					EnhancedComponent.BindAction(Action, ETriggerEvent::Started, ActionDelegate);
					EnhancedComponent.BindAction(Action, ETriggerEvent::Triggered, ActionDelegate);
					EnhancedComponent.BindActionValue(Action);

					FInputDebugKeyHandlerDynamicSignature DebugDelegate;
					DebugDelegate.BindUFunction(this, FName("OnDebug"));
					EnhancedComponent.BindDebugKey(FInputChord(EKeys::F), EInputEvent::IE_Pressed, DebugDelegate, true);
					bSetupRan = EnhancedComponent.HasBindings();
				}
			}
			)AS"),
			TEXT("AEnhancedInputBindingHandleActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("enhanced input binding handle actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("enhanced input binding handle actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		UEnhancedInputComponent* EnhancedComponent = NewObject<UEnhancedInputComponent>(Actor, TEXT("CoverageEnhancedBindingComponent"));
		UInputAction* InputAction = NewObject<UInputAction>(Actor, TEXT("CoverageEnhancedBindingAction"));
		ASSERT_THAT(IsNotNull(EnhancedComponent, TEXT("enhanced input component should be created for binding handles")));
		ASSERT_THAT(IsNotNull(InputAction, TEXT("input action should be created for binding handles")));
		if (EnhancedComponent == nullptr || InputAction == nullptr)
		{
			return;
		}

		FObjectPropertyBase* ActionProperty = FindFProperty<FObjectPropertyBase>(ScriptClass, TEXT("Action"));
		ASSERT_THAT(IsNotNull(ActionProperty, TEXT("Action property should be reflected")));
		if (ActionProperty == nullptr)
		{
			return;
		}
		ActionProperty->SetObjectPropertyValue_InContainer(Actor, InputAction);

		FFunctionInvoker SetupInvoker(*TestRunner, Actor, FName(TEXT("SetupEnhancedInput")));
		ASSERT_THAT(IsTrue(SetupInvoker.IsValid(), TEXT("SetupEnhancedInput should be invokable")));
		if (!SetupInvoker.IsValid())
		{
			return;
		}
		SetupInvoker.AddParam<UEnhancedInputComponent*>(EnhancedComponent);
		ASSERT_THAT(IsTrue(SetupInvoker.Call(), TEXT("SetupEnhancedInput should execute")));

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bSetupRan"), true,
			TEXT("AS Enhanced Input setup should observe component bindings"))));

		const TArray<TUniquePtr<FEnhancedInputActionEventBinding>>& EventBindings = EnhancedComponent->GetActionEventBindings();
		ASSERT_THAT(AreEqual(2, EventBindings.Num(), TEXT("BindAction should create Started and Triggered event bindings")));
		if (EventBindings.Num() != 2)
		{
			return;
		}
		ASSERT_THAT(IsTrue(EventBindings[0].IsValid(), TEXT("first enhanced input event binding should be valid")));
		ASSERT_THAT(IsTrue(EventBindings[1].IsValid(), TEXT("second enhanced input event binding should be valid")));
		if (!EventBindings[0].IsValid() || !EventBindings[1].IsValid())
		{
			return;
		}

		ASSERT_THAT(IsTrue(EventBindings[0]->GetAction() == InputAction, TEXT("first event binding should keep the requested action")));
		ASSERT_THAT(AreEqual(ETriggerEvent::Started, EventBindings[0]->GetTriggerEvent(), TEXT("first event binding should keep Started")));
		ASSERT_THAT(IsTrue(EventBindings[0]->IsBoundToObject(Actor), TEXT("first event binding should be bound to the AS actor")));
		ASSERT_THAT(IsTrue(EventBindings[1]->GetAction() == InputAction, TEXT("second event binding should keep the requested action")));
		ASSERT_THAT(AreEqual(ETriggerEvent::Triggered, EventBindings[1]->GetTriggerEvent(), TEXT("second event binding should keep Triggered")));
		ASSERT_THAT(IsTrue(EventBindings[1]->IsBoundToObject(Actor), TEXT("second event binding should be bound to the AS actor")));

		const uint32 TriggeredHandle = EventBindings[1]->GetHandle();
		ASSERT_THAT(IsTrue(TriggeredHandle != 0, TEXT("enhanced input event binding should expose a non-zero handle")));
		ASSERT_THAT(IsTrue(EnhancedComponent->RemoveBindingByHandle(TriggeredHandle), TEXT("RemoveBindingByHandle should remove the Triggered event binding")));
		ASSERT_THAT(AreEqual(1, EnhancedComponent->GetActionEventBindings().Num(), TEXT("event binding handle removal should leave one event binding")));

		const TArray<FEnhancedInputActionValueBinding>& ValueBindings = EnhancedComponent->GetActionValueBindings();
		ASSERT_THAT(AreEqual(1, ValueBindings.Num(), TEXT("BindActionValue should create one value binding")));
		if (ValueBindings.Num() != 1)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ValueBindings[0].GetAction() == InputAction, TEXT("value binding should keep the requested action")));
		ASSERT_THAT(IsTrue(ValueBindings[0].GetHandle() != 0, TEXT("value binding should expose a non-zero handle")));
		ASSERT_THAT(IsTrue(EnhancedComponent->RemoveActionValueBinding(0), TEXT("RemoveActionValueBinding should remove the AS-created value binding")));
		ASSERT_THAT(AreEqual(0, EnhancedComponent->GetActionValueBindings().Num(), TEXT("value binding removal should empty value bindings")));

		const TArray<TUniquePtr<FInputDebugKeyBinding>>& DebugBindings = EnhancedComponent->GetDebugKeyBindings();
		ASSERT_THAT(AreEqual(1, DebugBindings.Num(), TEXT("BindDebugKey should create one debug key binding")));
		if (DebugBindings.Num() != 1)
		{
			return;
		}
		ASSERT_THAT(IsTrue(DebugBindings[0].IsValid(), TEXT("debug key binding should be valid")));
		if (!DebugBindings[0].IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(DebugBindings[0]->GetHandle() != 0, TEXT("debug key binding should expose a non-zero handle")));
		ASSERT_THAT(IsTrue(EnhancedComponent->RemoveDebugKeyBinding(0), TEXT("RemoveDebugKeyBinding should remove the AS-created debug binding")));
		ASSERT_THAT(AreEqual(0, EnhancedComponent->GetDebugKeyBindings().Num(), TEXT("debug key removal should empty debug bindings")));

		ASSERT_THAT(IsTrue(EnhancedComponent->RemoveActionEventBinding(0), TEXT("RemoveActionEventBinding should remove the remaining event binding")));
		ASSERT_THAT(AreEqual(0, EnhancedComponent->GetActionEventBindings().Num(), TEXT("event binding removal should empty event bindings")));
		ASSERT_THAT(IsFalse(EnhancedComponent->HasBindings(), TEXT("enhanced input component should have no bindings after removals")));
	}

	TEST_METHOD(TouchStateQuerySurface)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageInput_TouchStateQuerySurface"));

		UClass* ScriptClass = CompileInputActorFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageInputTouchStateQuerySurface.as"),
			TEXT(R"AS(
			UCLASS()
			class ATouchStateQueryController : APlayerController
			{
				UPROPERTY()
				float32 TouchX = 0.0f;

				UPROPERTY()
				float32 TouchY = 0.0f;

				UPROPERTY()
				bool bTouchPressed = false;

				UFUNCTION()
				void CaptureTouch(ETouchIndex FingerIndex)
				{
					GetInputTouchState(FingerIndex, TouchX, TouchY, bTouchPressed);
				}

				UFUNCTION()
				bool HasTouchStateStorage()
				{
					return TouchX == 0.0f && TouchY == 0.0f && !bTouchPressed;
				}
			}
			)AS"),
			TEXT("ATouchStateQueryController"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("touch state query controller class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UFunction* CaptureFunction = ScriptClass->FindFunctionByName(TEXT("CaptureTouch"));
		ASSERT_THAT(IsNotNull(CaptureFunction, TEXT("CaptureTouch should be reflected")));
		if (CaptureFunction == nullptr)
		{
			return;
		}

		UFunction* StorageFunction = ScriptClass->FindFunctionByName(TEXT("HasTouchStateStorage"));
		ASSERT_THAT(IsNotNull(StorageFunction, TEXT("HasTouchStateStorage should be reflected")));
		if (StorageFunction == nullptr)
		{
			return;
		}

		const FNumericProperty* TouchXProperty = FindFProperty<FNumericProperty>(ScriptClass, TEXT("TouchX"));
		const FNumericProperty* TouchYProperty = FindFProperty<FNumericProperty>(ScriptClass, TEXT("TouchY"));
		ASSERT_THAT(IsNotNull(TouchXProperty, TEXT("TouchX should expose touch X storage")));
		ASSERT_THAT(IsNotNull(TouchYProperty, TEXT("TouchY should expose touch Y storage")));
		if (TouchXProperty == nullptr || TouchYProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(TouchXProperty->IsFloatingPoint(), TEXT("TouchX should use floating-point storage")));
		ASSERT_THAT(IsTrue(TouchYProperty->IsFloatingPoint(), TEXT("TouchY should use floating-point storage")));
		ASSERT_THAT(IsNotNull(FindFProperty<FBoolProperty>(ScriptClass, TEXT("bTouchPressed")), TEXT("bTouchPressed should expose touch pressed storage")));
		ASSERT_THAT(IsNotNull(CaptureFunction->FindPropertyByName(TEXT("FingerIndex")), TEXT("CaptureTouch should expose ETouchIndex input")));
		ASSERT_THAT(IsNotNull(CastField<FBoolProperty>(StorageFunction->GetReturnProperty()), TEXT("HasTouchStateStorage should return bool")));
	}

	TEST_METHOD(EnhancedInputTriggerEventReflectionPreservation)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageInput_TriggerEventReflection"));

		UClass* ScriptClass = CompileInputActorFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageInputTriggerEventReflection.as"),
			TEXT(R"AS(
			UCLASS()
			class ATriggerEventReflectionActor : AActor
			{
				UFUNCTION()
				void OnAction(FInputActionValue ActionValue, float32 ElapsedTime, float32 TriggeredTime, const UInputAction SourceAction)
				{
				}

				UFUNCTION()
				void Configure(UEnhancedInputComponent EnhancedComponent, UInputAction Action)
				{
					FEnhancedInputActionHandlerDynamicSignature Delegate;
					Delegate.BindUFunction(this, FName("OnAction"));
					EnhancedComponent.BindAction(Action, ETriggerEvent::Started, Delegate);
					EnhancedComponent.BindAction(Action, ETriggerEvent::Ongoing, Delegate);
					EnhancedComponent.BindAction(Action, ETriggerEvent::Triggered, Delegate);
					EnhancedComponent.BindAction(Action, ETriggerEvent::Completed, Delegate);
					EnhancedComponent.BindAction(Action, ETriggerEvent::Canceled, Delegate);
				}
			}
			)AS"),
			TEXT("ATriggerEventReflectionActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Enhanced Input trigger event reflection actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Enhanced Input trigger event reflection actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		UEnhancedInputComponent* EnhancedComponent = NewObject<UEnhancedInputComponent>(Actor, TEXT("CoverageTriggerEventComponent"));
		UInputAction* InputAction = NewObject<UInputAction>(Actor, TEXT("CoverageTriggerEventAction"));
		ASSERT_THAT(IsNotNull(EnhancedComponent, TEXT("Enhanced Input component should be created for trigger event reflection")));
		ASSERT_THAT(IsNotNull(InputAction, TEXT("Input action should be created for trigger event reflection")));
		if (EnhancedComponent == nullptr || InputAction == nullptr)
		{
			return;
		}

		FFunctionInvoker ConfigureInvoker(*TestRunner, Actor, FName(TEXT("Configure")));
		ASSERT_THAT(IsTrue(ConfigureInvoker.IsValid(), TEXT("Configure should be invokable for trigger event reflection")));
		if (!ConfigureInvoker.IsValid())
		{
			return;
		}
		ConfigureInvoker.AddParam<UEnhancedInputComponent*>(EnhancedComponent);
		ConfigureInvoker.AddParam<UInputAction*>(InputAction);
		ASSERT_THAT(IsTrue(ConfigureInvoker.Call(), TEXT("Configure should add every ETriggerEvent binding")));

		const TArray<TUniquePtr<FEnhancedInputActionEventBinding>>& Bindings = EnhancedComponent->GetActionEventBindings();
		ASSERT_THAT(AreEqual(5, Bindings.Num(), TEXT("Configure should create five ETriggerEvent bindings")));
		if (Bindings.Num() != 5)
		{
			return;
		}
		const ETriggerEvent ExpectedEvents[] = { ETriggerEvent::Started, ETriggerEvent::Ongoing, ETriggerEvent::Triggered, ETriggerEvent::Completed, ETriggerEvent::Canceled };
		for (int32 Index = 0; Index < 5; ++Index)
		{
			ASSERT_THAT(IsNotNull(Bindings[Index].Get(), TEXT("ETriggerEvent binding should remain valid")));
			if (Bindings[Index].IsValid())
			{
				ASSERT_THAT(AreEqual(ExpectedEvents[Index], Bindings[Index]->GetTriggerEvent(), TEXT("ETriggerEvent should survive AS BindAction reflection")));
			}
		}
	}

	TEST_METHOD(LegacyInputPriorityAndConsumeSurface)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageInput_LegacyPriorityAndConsume"));

		UClass* ScriptClass = CompileInputActorFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageInputLegacyPriorityAndConsume.as"),
			TEXT(R"AS(
			UCLASS()
			class ALegacyInputPriorityActor : AActor
			{
				UFUNCTION()
				void Configure(UInputComponent InputComponent)
				{
					FInputActionHandlerDynamicSignature Delegate;
					InputComponent.BindKey(EKeys::One, EInputEvent::IE_Pressed, Delegate, false);
					InputComponent.BindKey(EKeys::Two, EInputEvent::IE_Pressed, Delegate, true);
				}

				UFUNCTION()
				void OnDebug(FKey Key, FInputActionValue Value)
				{
				}

				UFUNCTION()
				void ConfigureDebug(UEnhancedInputComponent InputComponent)
				{
					FInputDebugKeyHandlerDynamicSignature Delegate;
					Delegate.BindUFunction(this, FName("OnDebug"));
					InputComponent.BindDebugKey(FInputChord(EKeys::Three), EInputEvent::IE_Pressed, Delegate, false);
				}
			}
			)AS"),
			TEXT("ALegacyInputPriorityActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("legacy input priority actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("legacy input priority actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		UInputComponent* InputComponent = NewObject<UInputComponent>(Actor, TEXT("CoverageLegacyInputComponent"));
		ASSERT_THAT(IsNotNull(InputComponent, TEXT("legacy input component should be created")));
		if (InputComponent == nullptr)
		{
			return;
		}
		InputComponent->Priority = 17;
		InputComponent->bBlockInput = true;

		FFunctionInvoker ConfigureInvoker(*TestRunner, Actor, FName(TEXT("Configure")));
		ASSERT_THAT(IsTrue(ConfigureInvoker.IsValid(), TEXT("legacy input Configure should be invokable")));
		if (!ConfigureInvoker.IsValid())
		{
			return;
		}
		ConfigureInvoker.AddParam<UInputComponent*>(InputComponent);
		ASSERT_THAT(IsTrue(ConfigureInvoker.Call(), TEXT("legacy input Configure should execute")));

		ASSERT_THAT(AreEqual(17, InputComponent->Priority, TEXT("InputComponent priority should remain observable")));
		ASSERT_THAT(IsTrue(InputComponent->bBlockInput, TEXT("InputComponent block policy should remain observable")));
		ASSERT_THAT(AreEqual(2, InputComponent->KeyBindings.Num(), TEXT("AS BindKey should create both consume variants")));
		if (InputComponent->KeyBindings.Num() == 2)
		{
			ASSERT_THAT(IsFalse(InputComponent->KeyBindings[0].bConsumeInput, TEXT("explicit false bConsumeInput should survive AS binding")));
			ASSERT_THAT(IsTrue(InputComponent->KeyBindings[1].bConsumeInput, TEXT("explicit true bConsumeInput should survive AS binding")));
		}

		UEnhancedInputComponent* EnhancedComponent = NewObject<UEnhancedInputComponent>(Actor, TEXT("CoveragePauseInputComponent"));
		ASSERT_THAT(IsNotNull(EnhancedComponent, TEXT("Enhanced Input component should be created for pause policy")));
		if (EnhancedComponent == nullptr)
		{
			return;
		}

		FFunctionInvoker DebugInvoker(*TestRunner, Actor, FName(TEXT("ConfigureDebug")));
		ASSERT_THAT(IsTrue(DebugInvoker.IsValid(), TEXT("ConfigureDebug should be invokable")));
		if (!DebugInvoker.IsValid())
		{
			return;
		}
		DebugInvoker.AddParam<UEnhancedInputComponent*>(EnhancedComponent);
		ASSERT_THAT(IsTrue(DebugInvoker.Call(), TEXT("ConfigureDebug should execute")));
		const TArray<TUniquePtr<FInputDebugKeyBinding>>& DebugBindings = EnhancedComponent->GetDebugKeyBindings();
		ASSERT_THAT(AreEqual(1, DebugBindings.Num(), TEXT("BindDebugKey should create one pause-policy binding")));
		if (DebugBindings.Num() == 1 && DebugBindings[0].IsValid())
		{
			ASSERT_THAT(IsFalse(DebugBindings[0]->bExecuteWhenPaused, TEXT("explicit false bExecuteWhenPaused should survive AS binding")));
		}
	}
};

TEST_CLASS_WITH_FLAGS(InputNativeDispatch, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    bool Invoke(UObject& Target, const TCHAR* Name, TConstArrayView<UObject*> Arguments)
    {
        UFunction* Function = Target.FindFunction(Name);
        if (!TestRunner->TestNotNull(Name, Function)) return false;
        FStructOnScope Parameters(Function);
        int32 Index = 0;
        for (TFieldIterator<FProperty> It(Function, EFieldIteratorFlags::ExcludeSuper); It; ++It)
        {
            if (!It->HasAnyPropertyFlags(CPF_Parm) || It->HasAnyPropertyFlags(CPF_ReturnParm)) continue;
            if (!TestRunner->TestTrue(TEXT("Supply native input objects in reflected declaration order"), Arguments.IsValidIndex(Index))) return false;
            auto* Field = CastField<FObjectPropertyBase>(*It);
            if (!TestRunner->TestNotNull(TEXT("Input setup argument must be a UObject property"), Field)) return false;
            UObject* Value = Arguments[Index++];
            if (!TestRunner->TestTrue(TEXT("Native input argument must match the declared class"), Value && Value->IsA(Field->PropertyClass))) return false;
            Field->SetObjectPropertyValue_InContainer(Parameters.GetStructMemory(), Value);
        }
        if (!TestRunner->TestEqual(TEXT("Supply every reflected input object"), Index, Arguments.Num())) return false;
        Target.ProcessEvent(Function, Parameters.GetStructMemory());
        return true;
    }
    UClass* Compile(FRuntimeLiteralFixture& Runtime, const TCHAR* Source)
    {
        FCompileObservation Observation;
        if (!TestRunner->TestTrue(TEXT("Native input dispatch source must publish"),
            Runtime.Compile(TEXT("NativeInputDispatch"), TEXT("NativeInputDispatch.as"), Source, Observation))) return nullptr;
        UClass* Class = Runtime.CompiledOwner->FindScriptClass(TEXT("AInputDispatchProbe"));
        TestRunner->TestNotNull(TEXT("Publish the native input dispatch probe"), Class);
        return Class;
    }
    TEST_METHOD(NativeActionAndAxisDelegatesInvokeScriptWithTheirValuesAndWorld)
    {
        FRuntimeLiteralFixture Runtime(*TestRunner);
        UClass* Class = Compile(Runtime, TEXT(R"AS(
            UCLASS() class AInputDispatchProbe : APawn
            {
                UPROPERTY() int ActionCalls = 0;
                UPROPERTY() int AxisCalls = 0;
                UPROPERTY() FName LastKey;
                UPROPERTY() float32 AxisValue = 0.0f;
                UPROPERTY() UWorld LastWorld;
                UFUNCTION() void Setup(UInputComponent Input)
                {
                    FInputActionHandlerDynamicSignature Action;
                    Action.BindUFunction(this, FName("OnAction"));
                    Input.BindAction(FName("Jump"), EInputEvent::IE_Pressed, Action);
                    FInputAxisHandlerDynamicSignature Axis;
                    Axis.BindUFunction(this, FName("OnAxis"));
                    Input.BindAxis(FName("Move"), Axis);
                }
                UFUNCTION() void OnAction(FKey Key) { ActionCalls++; LastKey = Key.GetKeyName(); LastWorld = GetCurrentWorld(); }
                UFUNCTION() void OnAxis(float32 Value) { AxisCalls++; AxisValue = Value; LastWorld = GetCurrentWorld(); }
            }
        )AS"));
        ASSERT_THAT(IsNotNull(Class)); if (!Class) return;
        FActorTestSpawner Spawner; Spawner.InitializeGameSubsystems();
        APawn& Pawn = Spawner.SpawnActorAt<APawn>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), Class);
        UInputComponent* Input = NewObject<UInputComponent>(&Pawn);
        UObject* Arguments[] = {Input};
        if (!Invoke(Pawn, TEXT("Setup"), MakeArrayView(Arguments))) return;
        ASSERT_THAT(AreEqual(1, Input->GetNumActionBindings()));
        ASSERT_THAT(AreEqual(1, Input->AxisBindings.Num()));
        if (Input->GetNumActionBindings() != 1 || Input->AxisBindings.Num() != 1) return;
        Input->GetActionBinding(0).ActionDelegate.Execute(EKeys::SpaceBar);
        Input->AxisBindings[0].AxisDelegate.Execute(0.375f);
        ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, &Pawn, TEXT("ActionCalls"), 1, TEXT("Native action callback count"))));
        ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, &Pawn, TEXT("AxisCalls"), 1, TEXT("Native axis callback count"))));
        ASSERT_THAT(IsTrue(VerifyByPath<FNameProperty, FName>(*TestRunner, &Pawn, TEXT("LastKey"), EKeys::SpaceBar.GetFName(), TEXT("Native action key"))));
        ASSERT_THAT(IsTrue(VerifyByPath<FFloatProperty, float>(*TestRunner, &Pawn, TEXT("AxisValue"), 0.375f, TEXT("Native axis value"))));
        auto* World = FindFProperty<FObjectPropertyBase>(Class, TEXT("LastWorld"));
        ASSERT_THAT(IsNotNull(World)); if (!World) return;
        ASSERT_THAT(AreEqual(static_cast<UObject*>(&Spawner.GetWorld()), World->GetObjectPropertyValue_InContainer(&Pawn)));
    }
    struct FNativeActionInstance : FInputActionInstance
    {
        explicit FNativeActionInstance(const UInputAction* Action) : FInputActionInstance(Action)
        {
            TriggerEvent = ETriggerEvent::Triggered;
            Value = FInputActionValue(FVector(1.25, -2.5, 3.75));
            ElapsedProcessedTime = 0.375f;
            ElapsedTriggeredTime = 0.125f;
        }
    };
    TEST_METHOD(NativeEnhancedDelegatePreservesActionValueTimesAndWorld)
    {
        FRuntimeLiteralFixture Runtime(*TestRunner);
        UClass* Class = Compile(Runtime, TEXT(R"AS(
            UCLASS() class AInputDispatchProbe : APawn
            {
                UPROPERTY() int Calls = 0;
                UPROPERTY() UInputAction ExpectedAction;
                UPROPERTY() bool SourceActionMatches = false;
                UPROPERTY() FVector Value;
                UPROPERTY() float32 Elapsed = 0.0f;
                UPROPERTY() float32 Triggered = 0.0f;
                UPROPERTY() UWorld LastWorld;
                UFUNCTION() void Setup(UEnhancedInputComponent Input, UInputAction Action)
                {
                    ExpectedAction = Action;
                    FEnhancedInputActionHandlerDynamicSignature Handler;
                    Handler.BindUFunction(this, FName("OnAction"));
                    Input.BindAction(Action, ETriggerEvent::Triggered, Handler);
                }
                UFUNCTION() void OnAction(FInputActionValue Input, float32 InElapsed, float32 InTriggered, const UInputAction SourceAction)
                {
                    Calls++; Value = Input.GetAxis3D(); Elapsed = InElapsed; Triggered = InTriggered; LastWorld = GetCurrentWorld(); SourceActionMatches = SourceAction == ExpectedAction;
                }
            }
        )AS"));
        ASSERT_THAT(IsNotNull(Class)); if (!Class) return;
        FActorTestSpawner Spawner; Spawner.InitializeGameSubsystems();
        APawn& Pawn = Spawner.SpawnActorAt<APawn>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), Class);
        auto* Input = NewObject<UEnhancedInputComponent>(&Pawn);
        auto* Action = NewObject<UInputAction>(&Pawn); Action->ValueType = EInputActionValueType::Axis3D;
        UObject* Arguments[] = {Input, Action};
        if (!Invoke(Pawn, TEXT("Setup"), MakeArrayView(Arguments))) return;
        ASSERT_THAT(AreEqual(1, Input->GetActionEventBindings().Num()));
        if (Input->GetActionEventBindings().Num() != 1) return;
        FNativeActionInstance Instance(Action);
        Input->GetActionEventBindings()[0]->Execute(Instance);
        ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, &Pawn, TEXT("Calls"), 1, TEXT("Native enhanced callback count"))));
        ASSERT_THAT(IsTrue(VerifyByPath<FFloatProperty, float>(*TestRunner, &Pawn, TEXT("Elapsed"), 0.375f, TEXT("Native enhanced elapsed time"))));
        ASSERT_THAT(IsTrue(VerifyByPath<FFloatProperty, float>(*TestRunner, &Pawn, TEXT("Triggered"), 0.125f, TEXT("Native enhanced triggered time"))));
        ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, &Pawn, TEXT("SourceActionMatches"), true, TEXT("Native enhanced source action"))));
        auto* Value = FindFProperty<FStructProperty>(Class, TEXT("Value"));
        auto* World = FindFProperty<FObjectPropertyBase>(Class, TEXT("LastWorld"));
        ASSERT_THAT(IsNotNull(Value)); ASSERT_THAT(IsNotNull(World)); if (!Value || !World) return;
        ASSERT_THAT(AreEqual(FVector(1.25, -2.5, 3.75), *Value->ContainerPtrToValuePtr<FVector>(&Pawn)));
        ASSERT_THAT(AreEqual(static_cast<UObject*>(&Spawner.GetWorld()), World->GetObjectPropertyValue_InContainer(&Pawn)));
    }
};

#endif
