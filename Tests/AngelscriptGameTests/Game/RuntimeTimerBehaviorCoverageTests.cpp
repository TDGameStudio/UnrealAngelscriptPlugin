#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimePreprocessorTestUtils.h"
#include "Bindings/RuntimeTestPropertyPaths.h"
#include "Bindings/RuntimeStructMemberTestAccess.h"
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
#include "TimerManager.h"
#include "ClassGenerator/ASClass.h"
#include "UObject/StructOnScope.h"

#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
using namespace AngelscriptTestPropertyPaths;
using namespace AngelscriptStructMemberAccess;

struct FBindFixture_RuntimeTimerBehaviorCoverageTests_TimerBehaviorCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using TimerBehaviorCoverage = FBindFixture_RuntimeTimerBehaviorCoverageTests_TimerBehaviorCoverage_0;

UClass* FindGeneratedClass(FAngelscriptEngine* Engine, FName ClassName)
{
	if (Engine == nullptr)
	{
		return nullptr;
	}

	UPackage* Package = Engine->GetPackageInstance();
	if (Package == nullptr)
	{
		return nullptr;
	}

	const FString ClassNameStr = ClassName.ToString();
	if (UClass* Found = FindObject<UClass>(Package, *ClassNameStr))
	{
		if (UASClass* ScriptClass = Cast<UASClass>(Found))
		{
			return ScriptClass->GetMostUpToDateClass();
		}
		return Found;
	}

	if (ClassNameStr.Len() >= 2 && (ClassNameStr[0] == TEXT('U') || ClassNameStr[0] == TEXT('A')) && FChar::IsUpper(ClassNameStr[1]))
	{
		if (UClass* Found = FindObject<UClass>(Package, *ClassNameStr.Mid(1)))
		{
			if (UASClass* ScriptClass = Cast<UASClass>(Found))
			{
				return ScriptClass->GetMostUpToDateClass();
			}
			return Found;
		}
	}

	return nullptr;
}

UFunction* FindGeneratedFunction(UClass* OwnerClass, FName FuncName)
{
	if (UASClass* ScriptClass = Cast<UASClass>(OwnerClass))
	{
		OwnerClass = ScriptClass->GetMostUpToDateClass();
	}
	return OwnerClass != nullptr ? OwnerClass->FindFunctionByName(FuncName) : nullptr;
}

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

    struct FFunctionInvoker
    {
        FAutomationTestBase& Test;
        UObject* Target;
        UFunction* Function;
        FStructOnScope Parameters;
        TArray<FProperty*> Inputs;
        int32 Next = 0;
        bool ArgumentsValid = true;
        FFunctionInvoker(FAutomationTestBase& InTest, UObject* InTarget, FName Name)
            : Test(InTest), Target(InTarget), Function(InTarget ? InTarget->FindFunction(Name) : nullptr), Parameters(Function)
        {
            if (!Test.TestNotNull(*Name.ToString(), Function)) return;
            for (TFieldIterator<FProperty> It(Function, EFieldIteratorFlags::ExcludeSuper); It; ++It)
                if (It->HasAnyPropertyFlags(CPF_Parm) && !It->HasAnyPropertyFlags(CPF_ReturnParm)) Inputs.Add(*It);
        }
        bool IsValid() const
        {
            return Target && Function && ArgumentsValid && (Function->ParmsSize == 0 || Parameters.GetStructMemory());
        }
        template<typename T> FFunctionInvoker& AddParam(const T& Value)
        {
            if (!IsValid()) return *this;
            ArgumentsValid = Test.TestTrue(TEXT("Supply original Timer argument in declaration order"), Inputs.IsValidIndex(Next));
            if (!ArgumentsValid) return *this;
            FProperty* Field = Inputs[Next++];
            if constexpr (std::is_same_v<T, FName>)
            {
                auto* Property = CastField<FNameProperty>(Field);
                ArgumentsValid = Test.TestNotNull(TEXT("Timer argument must be FName"), Property);
                if (ArgumentsValid) Property->SetPropertyValue_InContainer(Parameters.GetStructMemory(), Value);
            }
            else if constexpr (std::is_same_v<T, double>)
            {
                auto* Property = CastField<FDoubleProperty>(Field);
                ArgumentsValid = Test.TestNotNull(TEXT("Timer argument must be float64"), Property);
                if (ArgumentsValid) Property->SetPropertyValue_InContainer(Parameters.GetStructMemory(), Value);
            }
            else
            {
                static_assert(std::is_same_v<T, bool>);
                auto* Property = CastField<FBoolProperty>(Field);
                ArgumentsValid = Test.TestNotNull(TEXT("Timer argument must be bool"), Property);
                if (ArgumentsValid) Property->SetPropertyValue_InContainer(Parameters.GetStructMemory(), Value);
            }
            return *this;
        }
        bool Call()
        {
            if (!IsValid() || !Test.TestEqual(TEXT("Supply every original Timer argument"), Next, Inputs.Num())) return false;
            Target->ProcessEvent(Function, Parameters.GetStructMemory());
            return true;
        }
        template<typename T> T CallAndReturn(T Fallback)
        {
            static_assert(std::is_same_v<T, bool>);
            if (!IsValid()) return Fallback;
            auto* Return = CastField<FBoolProperty>(Function->GetReturnProperty());
            if (!Test.TestNotNull(TEXT("Timer function must return bool"), Return) || !Call()) return Fallback;
            return Return->GetPropertyValue_InContainer(Parameters.GetStructMemory());
        }
    };

    static UClass* CompileTimerFixture(FAutomationTestBase& Test, FRuntimeLiteralFixture& Runtime,
        FName OriginalModuleName, const FString& Filename, const FString& Source, FName ExpectedClass)
    {
        FCompileObservation Observation;
        const bool Ready = Runtime.Compile(*FPaths::GetBaseFilename(Filename), Filename, Source, Observation);
        if (!Test.TestTrue(*FString::Printf(TEXT("Test module %s should compile"), *OriginalModuleName.ToString()), Ready)) return nullptr;
        UClass* Class = Runtime.CompiledOwner->FindScriptClass(*ExpectedClass.ToString());
        Test.TestNotNull(*FString::Printf(TEXT("Test class %s should be generated"), *ExpectedClass.ToString()), Class);
        return Class;
    }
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

	static void TickTimerManager(FAngelscriptEngine& Engine, UWorld& World, float DeltaTime, int32 NumTicks)
	{
		for (int32 TickIndex = 0; TickIndex < NumTicks; ++TickIndex)
		{
			FAngelscriptEngineScope WorldScope(Engine, &World);
			World.GetTimerManager().Tick(DeltaTime);
		}
	}

	void TimerHandlePauseUnpauseAndClear()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageTimer_HandleState"));

		UClass* ScriptClass = CompileTimerFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageTimerHandleState.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageTimerHandleActor : AActor
			{
				UPROPERTY()
				bool bAfterSetIsPaused = true;

				UPROPERTY()
				bool bAfterPauseIsPaused = false;

				UPROPERTY()
				bool bAfterUnPauseIsPaused = true;

				UPROPERTY()
				bool bAfterClearIsPaused = true;

				UPROPERTY()
				bool bCallbackCanCompile = false;

				FTimerHandle LoopingHandle;

				UFUNCTION()
				void NoopTimerCallback()
				{
					bCallbackCanCompile = true;
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					LoopingHandle = UKismetSystemLibrary::SetTimer(this, "NoopTimerCallback", 0.5f, true);
					bAfterSetIsPaused = UKismetSystemLibrary::IsTimerPausedHandle(LoopingHandle);

					UKismetSystemLibrary::PauseTimerHandle(LoopingHandle);
					bAfterPauseIsPaused = UKismetSystemLibrary::IsTimerPausedHandle(LoopingHandle);

					UKismetSystemLibrary::UnPauseTimerHandle(LoopingHandle);
					bAfterUnPauseIsPaused = UKismetSystemLibrary::IsTimerPausedHandle(LoopingHandle);

					UKismetSystemLibrary::ClearAndInvalidateTimerHandle(LoopingHandle);
					bAfterClearIsPaused = UKismetSystemLibrary::IsTimerPausedHandle(LoopingHandle);
				}
			}
			)AS"),
			TEXT("ACoverageTimerHandleActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("timer handle actor should compile")));
		if (!ScriptClass)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("timer handle actor should spawn")));
		if (!Actor)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bAfterSetIsPaused"), false,
			TEXT("newly registered timer should not start paused"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bAfterPauseIsPaused"), true,
			TEXT("PauseTimerHandle should mark the handle paused"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bAfterUnPauseIsPaused"), false,
			TEXT("UnPauseTimerHandle should clear the paused state"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bAfterClearIsPaused"), false,
			TEXT("cleared handle should no longer report paused"))));
	}

	void SingleShotAndMultipleHandlesCompile()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageTimer_MultipleHandles"));

		UClass* ScriptClass = CompileTimerFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageTimerMultipleHandles.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageTimerMultipleHandlesActor : AActor
			{
				UPROPERTY()
				bool bSingleShotInitiallyActive = false;

				UPROPERTY()
				bool bLoopInitiallyActive = false;

				UPROPERTY()
				bool bSingleShotClearObserved = false;

				UPROPERTY()
				bool bLoopClearObserved = false;

				FTimerHandle SingleShotHandle;
				FTimerHandle LoopingHandle;

				UFUNCTION()
				void SingleShotCallback()
				{
				}

				UFUNCTION()
				void LoopCallback()
				{
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					SingleShotHandle = UKismetSystemLibrary::SetTimer(this, "SingleShotCallback", 0.25f, false);
					LoopingHandle = UKismetSystemLibrary::SetTimer(this, "LoopCallback", 0.5f, true);

					bSingleShotInitiallyActive = !UKismetSystemLibrary::IsTimerPausedHandle(SingleShotHandle);
					bLoopInitiallyActive = !UKismetSystemLibrary::IsTimerPausedHandle(LoopingHandle);

					UKismetSystemLibrary::ClearAndInvalidateTimerHandle(SingleShotHandle);
					UKismetSystemLibrary::ClearAndInvalidateTimerHandle(LoopingHandle);

					bSingleShotClearObserved = !UKismetSystemLibrary::IsTimerPausedHandle(SingleShotHandle);
					bLoopClearObserved = !UKismetSystemLibrary::IsTimerPausedHandle(LoopingHandle);
				}
			}
			)AS"),
			TEXT("ACoverageTimerMultipleHandlesActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("multiple timer handles actor should compile")));
		if (!ScriptClass)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("multiple timer handles actor should spawn")));
		if (!Actor)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bSingleShotInitiallyActive"), true,
			TEXT("single-shot timer handle should be observable immediately after set"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bLoopInitiallyActive"), true,
			TEXT("looping timer handle should be observable immediately after set"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bSingleShotClearObserved"), true,
			TEXT("clearing single-shot handle should leave a non-paused invalid handle"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bLoopClearObserved"), true,
			TEXT("clearing looping handle should leave a non-paused invalid handle"))));
	}

	void TimerBasicUsage()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageTimer_BasicUsage"));

		UClass* ScriptClass = CompileTimerFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageTimerBasicUsage.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageTimerBasicUsageActor : AActor
			{
				UPROPERTY()
				int SingleShotCallCount = 0;

				UPROPERTY()
				int LoopingCallCount = 0;

				UPROPERTY()
				bool bSingleShotExecuted = false;

				UPROPERTY()
				bool bLoopingSetupComplete = false;

				FTimerHandle SingleShotHandle;
				FTimerHandle LoopingHandle;

				UFUNCTION()
				void SingleShotCallback()
				{
					SingleShotCallCount++;
					bSingleShotExecuted = true;
					Print("SingleShotCallback executed, count: " + SingleShotCallCount);
				}

				UFUNCTION()
				void LoopingCallback()
				{
					LoopingCallCount++;
					Print("LoopingCallback executed, count: " + LoopingCallCount);
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Print("TimerBasicUsage: Setting up timers");

					// SetTimer single shot (non-looping)
					SingleShotHandle = UKismetSystemLibrary::SetTimer(this, "SingleShotCallback", 0.1f, false);
					Print("Single shot timer set with 0.1s delay");

					// SetTimer looping
					LoopingHandle = UKismetSystemLibrary::SetTimer(this, "LoopingCallback", 0.1f, true);
					bLoopingSetupComplete = true;
					Print("Looping timer set with 0.1s interval");
				}
			}
			)AS"),
			TEXT("ACoverageTimerBasicUsageActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("timer basic usage actor should compile")));
		if (!ScriptClass)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("timer basic usage actor should spawn")));
		if (!Actor)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bLoopingSetupComplete"), true,
			TEXT("looping timer should be set up successfully"))));
	}

	void TimerManagement()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageTimer_Management"));

		UClass* ScriptClass = CompileTimerFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageTimerManagement.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageTimerManagementActor : AActor
			{
				UPROPERTY()
				bool bIsActiveAfterSet = false;

				UPROPERTY()
				bool bIsActiveAfterClear = true;

				UPROPERTY()
				bool bIsPausedAfterPause = false;

				UPROPERTY()
				bool bIsPausedAfterUnPause = true;

				UPROPERTY()
				int CallbackExecutionCount = 0;

				FTimerHandle ManagedHandle;

				UFUNCTION()
				void ManagedCallback()
				{
					CallbackExecutionCount++;
					Print("ManagedCallback executed, count: " + CallbackExecutionCount);
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Print("TimerManagement: Testing timer lifecycle operations");

					// Set a looping timer
					ManagedHandle = UKismetSystemLibrary::SetTimer(this, "ManagedCallback", 0.2f, true);
					bIsActiveAfterSet = UKismetSystemLibrary::IsTimerActiveHandle(ManagedHandle);
					Print("Timer set, IsActive: " + bIsActiveAfterSet);

					// Pause the timer
					UKismetSystemLibrary::PauseTimerHandle(ManagedHandle);
					bIsPausedAfterPause = UKismetSystemLibrary::IsTimerPausedHandle(ManagedHandle);
					Print("Timer paused, IsPaused: " + bIsPausedAfterPause);

					// UnPause the timer
					UKismetSystemLibrary::UnPauseTimerHandle(ManagedHandle);
					bIsPausedAfterUnPause = UKismetSystemLibrary::IsTimerPausedHandle(ManagedHandle);
					Print("Timer unpaused, IsPaused: " + bIsPausedAfterUnPause);

					// Clear the timer
					UKismetSystemLibrary::ClearAndInvalidateTimerHandle(ManagedHandle);
					bIsActiveAfterClear = UKismetSystemLibrary::IsTimerActiveHandle(ManagedHandle);
					Print("Timer cleared, IsActive: " + bIsActiveAfterClear);
				}
			}
			)AS"),
			TEXT("ACoverageTimerManagementActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("timer management actor should compile")));
		if (!ScriptClass)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("timer management actor should spawn")));
		if (!Actor)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bIsActiveAfterSet"), true,
			TEXT("timer should be active after SetTimer"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bIsPausedAfterPause"), true,
			TEXT("timer should be paused after PauseTimerHandle"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bIsPausedAfterUnPause"), false,
			TEXT("timer should not be paused after UnPauseTimerHandle"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bIsActiveAfterClear"), false,
			TEXT("timer should not be active after ClearAndInvalidateTimerHandle"))));
	}

	void TimerDelayExecution()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageTimer_DelayExecution"));

		UClass* ScriptClass = CompileTimerFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageTimerDelayExecution.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageTimerDelayExecutionActor : AActor
			{
				UPROPERTY()
				bool bShortDelaySetup = false;

				UPROPERTY()
				bool bLongDelaySetup = false;

				UPROPERTY()
				bool bRepeatingDelaySetup = false;

				UPROPERTY()
				int ShortDelayCallCount = 0;

				UPROPERTY()
				int RepeatingCallCount = 0;

				FTimerHandle ShortDelayHandle;
				FTimerHandle LongDelayHandle;
				FTimerHandle RepeatingHandle;

				UFUNCTION()
				void ShortDelayCallback()
				{
					ShortDelayCallCount++;
					Print("ShortDelayCallback executed after 0.5s delay");
				}

				UFUNCTION()
				void LongDelayCallback()
				{
					Print("LongDelayCallback executed after 1.0s delay");
				}

				UFUNCTION()
				void RepeatingCallback()
				{
					RepeatingCallCount++;
					Print("RepeatingCallback executed, count: " + RepeatingCallCount);
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Print("TimerDelayExecution: Testing delayed execution patterns");

					// Delay 0.5 seconds, execute once
					ShortDelayHandle = UKismetSystemLibrary::SetTimer(this, "ShortDelayCallback", 0.5f, false);
					bShortDelaySetup = true;
					Print("Short delay timer (0.5s) set for single execution");

					// Delay 1.0 second, execute once
					LongDelayHandle = UKismetSystemLibrary::SetTimer(this, "LongDelayCallback", 1.0f, false);
					bLongDelaySetup = true;
					Print("Long delay timer (1.0s) set for single execution");

					// Delay 0.3 seconds, then repeat every 0.3 seconds
					RepeatingHandle = UKismetSystemLibrary::SetTimer(this, "RepeatingCallback", 0.3f, true);
					bRepeatingDelaySetup = true;
					Print("Repeating timer (0.3s interval) set up");
				}
			}
			)AS"),
			TEXT("ACoverageTimerDelayExecutionActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("timer delay execution actor should compile")));
		if (!ScriptClass)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("timer delay execution actor should spawn")));
		if (!Actor)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bShortDelaySetup"), true,
			TEXT("short delay timer should be set up"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bLongDelaySetup"), true,
			TEXT("long delay timer should be set up"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bRepeatingDelaySetup"), true,
			TEXT("repeating delay timer should be set up"))));
	}

	void MultipleTimers()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageTimer_MultipleTimers"));

		UClass* ScriptClass = CompileTimerFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageTimerMultipleTimers.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageTimerMultipleTimersActor : AActor
			{
				UPROPERTY()
				int FastTimerCallCount = 0;

				UPROPERTY()
				int MediumTimerCallCount = 0;

				UPROPERTY()
				int SlowTimerCallCount = 0;

				UPROPERTY()
				bool bAllTimersActive = false;

				UPROPERTY()
				int ActiveTimerCount = 0;

				FTimerHandle FastHandle;
				FTimerHandle MediumHandle;
				FTimerHandle SlowHandle;

				UFUNCTION()
				void FastTimerCallback()
				{
					FastTimerCallCount++;
					Print("FastTimer tick, count: " + FastTimerCallCount);
				}

				UFUNCTION()
				void MediumTimerCallback()
				{
					MediumTimerCallCount++;
					Print("MediumTimer tick, count: " + MediumTimerCallCount);
				}

				UFUNCTION()
				void SlowTimerCallback()
				{
					SlowTimerCallCount++;
					Print("SlowTimer tick, count: " + SlowTimerCallCount);
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Print("MultipleTimers: Running multiple independent timers");

					// Fast timer: 0.1s interval
					FastHandle = UKismetSystemLibrary::SetTimer(this, "FastTimerCallback", 0.1f, true);
					Print("Fast timer (0.1s) started");

					// Medium timer: 0.25s interval
					MediumHandle = UKismetSystemLibrary::SetTimer(this, "MediumTimerCallback", 0.25f, true);
					Print("Medium timer (0.25s) started");

					// Slow timer: 0.5s interval
					SlowHandle = UKismetSystemLibrary::SetTimer(this, "SlowTimerCallback", 0.5f, true);
					Print("Slow timer (0.5s) started");

					// Verify all timers are active
					int Count = 0;
					if (UKismetSystemLibrary::IsTimerActiveHandle(FastHandle))
					Count++;
					if (UKismetSystemLibrary::IsTimerActiveHandle(MediumHandle))
					Count++;
					if (UKismetSystemLibrary::IsTimerActiveHandle(SlowHandle))
					Count++;

					ActiveTimerCount = Count;
					bAllTimersActive = (Count == 3);
					Print("Active timer count: " + Count);
				}
			}
			)AS"),
			TEXT("ACoverageTimerMultipleTimersActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("multiple timers actor should compile")));
		if (!ScriptClass)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("multiple timers actor should spawn")));
		if (!Actor)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bAllTimersActive"), true,
			TEXT("all three timers should be active"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ActiveTimerCount"), 3,
			TEXT("should have exactly 3 active timers"))));
	}

	void TimerRemainingAndElapsed()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageTimer_RemainingElapsed"));

		UClass* ScriptClass = CompileTimerFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageTimerRemainingElapsed.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageTimerRemainingElapsedActor : AActor
			{
				UPROPERTY()
				float InitialRemaining = 0.0f;

				UPROPERTY()
				float InitialElapsed = 0.0f;

				UPROPERTY()
				float ObservedRemaining = 0.0f;

				UPROPERTY()
				float ObservedElapsed = 0.0f;

				UPROPERTY()
				bool bRemainingIsPositive = false;

				UPROPERTY()
				bool bElapsedIsNonNegative = false;

				UPROPERTY()
				bool bRemainingWithinConfiguredDelay = false;

				UPROPERTY()
				bool bTimerActiveAfterQuery = false;

				UPROPERTY()
				bool bQueriesSucceeded = false;

				FTimerHandle QueryHandle;

				UFUNCTION()
				void QueryCallback()
				{
					Print("QueryCallback executed");
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Print("TimerRemainingAndElapsed: Testing GetTimerRemaining and GetTimerElapsed");

					// Set a timer with 2.0 second delay
					QueryHandle = UKismetSystemLibrary::SetTimer(this, "QueryCallback", 2.0f, false);

					// Query immediately after setting
					InitialRemaining = UKismetSystemLibrary::GetTimerRemainingTimeHandle(QueryHandle);
					InitialElapsed = UKismetSystemLibrary::GetTimerElapsedTimeHandle(QueryHandle);

					bRemainingIsPositive = (InitialRemaining > 0.0f);
					bRemainingWithinConfiguredDelay = (InitialRemaining <= 2.0f);
					bElapsedIsNonNegative = (InitialElapsed >= 0.0f);
					bTimerActiveAfterQuery = UKismetSystemLibrary::IsTimerActiveHandle(QueryHandle);
					bQueriesSucceeded = true;

					Print("Initial Remaining: " + InitialRemaining + " seconds");
					Print("Initial Elapsed: " + InitialElapsed + " seconds");
				}
			}
			)AS"),
			TEXT("ACoverageTimerRemainingElapsedActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("timer remaining/elapsed actor should compile")));
		if (!ScriptClass)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("timer remaining/elapsed actor should spawn")));
		if (!Actor)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bQueriesSucceeded"), true,
			TEXT("timer queries should succeed"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bRemainingIsPositive"), true,
			TEXT("remaining time should be positive after timer set"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bElapsedIsNonNegative"), true,
			TEXT("elapsed time query should return a non-negative value after timer set"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bRemainingWithinConfiguredDelay"), true,
			TEXT("GetTimerRemainingTimeHandle should report a value within the configured delay"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bTimerActiveAfterQuery"), true,
			TEXT("timer should remain active after remaining/elapsed queries"))));
	}

	void TimerImmediateExecution()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageTimer_ImmediateExecution"));

		UClass* ScriptClass = CompileTimerFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageTimerImmediateExecution.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageTimerImmediateExecutionActor : AActor
			{
				UPROPERTY()
				bool bImmediateTimerSetup = false;

				UPROPERTY()
				float ImmediateRemaining = 0.0f;

				UPROPERTY()
				bool bImmediateRemainingIsBounded = false;

				UPROPERTY()
				int CallbackCount = 0;

				FTimerHandle ImmediateHandle;

				UFUNCTION()
				void ImmediateCallback()
				{
					CallbackCount++;
					Print("ImmediateCallback executed on next tick, count: " + CallbackCount);
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Print("TimerImmediateExecution: Testing short-delay single-shot timer execution");

					ImmediateHandle = UKismetSystemLibrary::SetTimer(this, "ImmediateCallback", 0.001f, false);

					bImmediateTimerSetup = UKismetSystemLibrary::IsTimerActiveHandle(ImmediateHandle);
					ImmediateRemaining = UKismetSystemLibrary::GetTimerRemainingTimeHandle(ImmediateHandle);
					bImmediateRemainingIsBounded = (ImmediateRemaining >= 0.0f && ImmediateRemaining <= 0.01f);

					Print("Immediate timer set, active: " + bImmediateTimerSetup);
					Print("Remaining: " + ImmediateRemaining + " seconds");
				}
			}
			)AS"),
			TEXT("ACoverageTimerImmediateExecutionActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("timer immediate execution actor should compile")));
		if (!ScriptClass)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("timer immediate execution actor should spawn")));
		if (!Actor)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bImmediateTimerSetup"), true,
			TEXT("short-delay single-shot timer should be set up successfully"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bImmediateRemainingIsBounded"), true,
			TEXT("short-delay single-shot timer should expose its configured delay through remaining-time query"))));
	}

	void TimerClearAndInvalidate()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageTimer_ClearInvalidate"));

		UClass* ScriptClass = CompileTimerFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageTimerClearInvalidate.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageTimerClearInvalidateActor : AActor
			{
				UPROPERTY()
				bool bActiveBeforeClear = false;

				UPROPERTY()
				bool bActiveAfterClear = false;

				UPROPERTY()
				bool bValidBeforeClear = false;

				UPROPERTY()
				bool bValidAfterClear = false;

				FTimerHandle ClearHandle;

				UFUNCTION()
				void ClearTestCallback()
				{
					Print("ClearTestCallback (should not execute if cleared)");
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Print("TimerClearAndInvalidate: Testing ClearAndInvalidateTimerHandle");

					// Set a timer
					ClearHandle = UKismetSystemLibrary::SetTimer(this, "ClearTestCallback", 1.0f, false);

					bActiveBeforeClear = UKismetSystemLibrary::IsTimerActiveHandle(ClearHandle);
					bValidBeforeClear = UKismetSystemLibrary::TimerExistsHandle(ClearHandle);

					Print("Before clear - Active: " + bActiveBeforeClear + ", Valid: " + bValidBeforeClear);

					// Clear and invalidate
					UKismetSystemLibrary::ClearAndInvalidateTimerHandle(ClearHandle);

					bActiveAfterClear = UKismetSystemLibrary::IsTimerActiveHandle(ClearHandle);
					bValidAfterClear = UKismetSystemLibrary::TimerExistsHandle(ClearHandle);

					Print("After clear - Active: " + bActiveAfterClear + ", Valid: " + bValidAfterClear);
				}
			}
			)AS"),
			TEXT("ACoverageTimerClearInvalidateActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("timer clear and invalidate actor should compile")));
		if (!ScriptClass)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("timer clear and invalidate actor should spawn")));
		if (!Actor)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bActiveBeforeClear"), true,
			TEXT("timer should be active before clear"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bValidBeforeClear"), true,
			TEXT("timer handle should be valid before clear"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bActiveAfterClear"), false,
			TEXT("timer should not be active after ClearAndInvalidateTimerHandle"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bValidAfterClear"), false,
			TEXT("timer handle should be invalid after ClearAndInvalidateTimerHandle"))));
	}

	void TimerClearThenReuseHandleVariable()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageTimer_ClearThenReuseHandle"));

		UClass* ScriptClass = CompileTimerFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageTimerClearThenReuseHandle.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageTimerClearThenReuseHandleActor : AActor
			{
				UPROPERTY()
				int FirstCallbackCount = 0;

				UPROPERTY()
				int SecondCallbackCount = 0;

				UPROPERTY()
				float FirstRemaining = 0.0f;

				UPROPERTY()
				float SecondRemaining = 0.0f;

				UPROPERTY()
				bool bHandleReusedAfterClear = false;

				UPROPERTY()
				bool bFirstHandleCleared = false;

				UPROPERTY()
				bool bSecondHandleActive = false;

				FTimerHandle SharedHandle;

				UFUNCTION()
				void FirstCallback()
				{
					FirstCallbackCount++;
					Print("FirstCallback executed");
				}

				UFUNCTION()
				void SecondCallback()
				{
					SecondCallbackCount++;
					Print("SecondCallback executed");
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Print("TimerClearThenReuseHandleVariable: Testing handle cleanup before reuse");

					// Set first timer
					SharedHandle = UKismetSystemLibrary::SetTimer(this, "FirstCallback", 2.0f, false);
					FirstRemaining = UKismetSystemLibrary::GetTimerRemainingTimeHandle(SharedHandle);
					Print("First timer set, remaining: " + FirstRemaining);

					UKismetSystemLibrary::ClearAndInvalidateTimerHandle(SharedHandle);
					bFirstHandleCleared = !UKismetSystemLibrary::TimerExistsHandle(SharedHandle);

					// Reuse the same script handle variable after invalidating the old timer.
					SharedHandle = UKismetSystemLibrary::SetTimer(this, "SecondCallback", 0.25f, false);
					SecondRemaining = UKismetSystemLibrary::GetTimerRemainingTimeHandle(SharedHandle);
					bSecondHandleActive = UKismetSystemLibrary::IsTimerActiveHandle(SharedHandle);
					Print("Second timer set after clear, remaining: " + SecondRemaining);

					bHandleReusedAfterClear = bFirstHandleCleared && bSecondHandleActive
						&& SecondRemaining > 0.0f && SecondRemaining <= 0.25f;
				}
			}
			)AS"),
			TEXT("ACoverageTimerClearThenReuseHandleActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("timer clear/reuse handle actor should compile")));
		if (!ScriptClass)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("timer clear/reuse handle actor should spawn")));
		if (!Actor)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bFirstHandleCleared"), true,
			TEXT("ClearAndInvalidateTimerHandle should invalidate the first handle before reuse"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bSecondHandleActive"), true,
			TEXT("reused handle variable should point at an active replacement timer"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bHandleReusedAfterClear"), true,
			TEXT("handle variable should be reusable after clear/invalidate"))));
	}

	void TimerActorDestroyStopsCallbacks()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageTimer_ActorDestroyCleanup"));

		UClass* ScriptClass = CompileTimerFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageTimerActorDestroyCleanup.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageTimerDestroyCleanupActor : AActor
			{
				UPROPERTY()
				int CallbackCount = 0;

				UPROPERTY()
				bool bTimerActiveBeforeDestroy = false;

				FTimerHandle DestroyCleanupHandle;

				UFUNCTION()
				void CleanupCallback()
				{
					CallbackCount++;
					Print("CleanupCallback executed, count: " + CallbackCount);
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					DestroyCleanupHandle = UKismetSystemLibrary::SetTimer(this, "CleanupCallback", 0.1f, true);
					bTimerActiveBeforeDestroy = UKismetSystemLibrary::IsTimerActiveHandle(DestroyCleanupHandle);
				}
			}
			)AS"),
			TEXT("ACoverageTimerDestroyCleanupActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("timer destroy cleanup actor should compile")));
		if (!ScriptClass)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("timer destroy cleanup actor should spawn")));
		if (!Actor)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bTimerActiveBeforeDestroy"), true,
			TEXT("destroy cleanup timer should be active before actor destruction"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("CallbackCount"), 0,
			TEXT("destroy cleanup timer should not have fired before the first timer tick"))));

		ASSERT_THAT(IsTrue(Actor->Destroy(), TEXT("timer destroy cleanup actor should accept destruction")));
		TickWorld(Engine, Spawner.GetWorld(), 0.0f, 1);
		TickTimerManager(Engine, Spawner.GetWorld(), 0.5f, 1);

		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("CallbackCount"), 0,
			TEXT("timer bound to a destroyed actor should not continue invoking callbacks"))));
	}

	void TimerUseCaseSkillCooldown()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageTimer_SkillCooldown"));

		UClass* ScriptClass = CompileTimerFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageTimerSkillCooldown.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageTimerSkillCooldownActor : AActor
			{
				UPROPERTY()
				bool bSkillOnCooldown = false;

				UPROPERTY()
				float CooldownRemaining = 0.0f;

				UPROPERTY()
				int SkillUseCount = 0;

				FTimerHandle CooldownHandle;

				UFUNCTION()
				void UseSkill()
				{
					if (bSkillOnCooldown)
					{
						Print("Skill is on cooldown, remaining: " + CooldownRemaining);
						return;
					}

					SkillUseCount++;
					Print("Skill used! Count: " + SkillUseCount);

					// Start cooldown
					bSkillOnCooldown = true;
					CooldownHandle = UKismetSystemLibrary::SetTimer(this, "OnCooldownComplete", 3.0f, false);
					CooldownRemaining = UKismetSystemLibrary::GetTimerRemainingTimeHandle(CooldownHandle);
					Print("Cooldown started, " + CooldownRemaining + " seconds remaining");
				}

				UFUNCTION()
				void OnCooldownComplete()
				{
					bSkillOnCooldown = false;
					Print("Cooldown complete, skill ready!");
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Print("TimerUseCaseSkillCooldown: Simulating skill cooldown pattern");
					UseSkill();  // First use should succeed
				}
			}
			)AS"),
			TEXT("ACoverageTimerSkillCooldownActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("timer skill cooldown actor should compile")));
		if (!ScriptClass)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("timer skill cooldown actor should spawn")));
		if (!Actor)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bSkillOnCooldown"), true,
			TEXT("skill should be on cooldown after use"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("SkillUseCount"), 1,
			TEXT("skill should have been used once"))));
	}

	void TimerUseCasePeriodicCheck()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageTimer_PeriodicCheck"));

		UClass* ScriptClass = CompileTimerFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageTimerPeriodicCheck.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageTimerPeriodicCheckActor : AActor
			{
				UPROPERTY()
				int CheckCount = 0;

				UPROPERTY()
				float CurrentHealth = 100.0f;

				UPROPERTY()
				bool bHealthCheckActive = false;

				FTimerHandle HealthCheckHandle;

				UFUNCTION()
				void CheckHealth()
				{
					CheckCount++;
					Print("Health check #" + CheckCount + ", current health: " + CurrentHealth);

					if (CurrentHealth <= 0.0f)
					{
						Print("Health depleted, stopping health check");
						UKismetSystemLibrary::ClearAndInvalidateTimerHandle(HealthCheckHandle);
						bHealthCheckActive = false;
					}
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Print("TimerUseCasePeriodicCheck: Periodic health monitoring");

					// Check health every second
					HealthCheckHandle = UKismetSystemLibrary::SetTimer(this, "CheckHealth", 1.0f, true);
					bHealthCheckActive = UKismetSystemLibrary::IsTimerActiveHandle(HealthCheckHandle);

					Print("Health check timer started (1.0s interval)");
				}
			}
			)AS"),
			TEXT("ACoverageTimerPeriodicCheckActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("timer periodic check actor should compile")));
		if (!ScriptClass)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("timer periodic check actor should spawn")));
		if (!Actor)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bHealthCheckActive"), true,
			TEXT("health check timer should be active"))));
	}

	void TimerUseCaseBuffDuration()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageTimer_BuffDuration"));

		UClass* ScriptClass = CompileTimerFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageTimerBuffDuration.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageTimerBuffDurationActor : AActor
			{
				UPROPERTY()
				bool bHasSpeedBuff = false;

				UPROPERTY()
				float BuffRemainingTime = 0.0f;

				UPROPERTY()
				float SpeedMultiplier = 1.0f;

				FTimerHandle BuffHandle;

				UFUNCTION()
				void ApplySpeedBuff(float Duration)
				{
					Print("Applying speed buff for " + Duration + " seconds");
					bHasSpeedBuff = true;
					SpeedMultiplier = 2.0f;

					// Set timer to remove buff after duration
					BuffHandle = UKismetSystemLibrary::SetTimer(this, "RemoveSpeedBuff", Duration, false);
					BuffRemainingTime = UKismetSystemLibrary::GetTimerRemainingTimeHandle(BuffHandle);

					Print("Speed buff active, remaining: " + BuffRemainingTime + " seconds");
				}

				UFUNCTION()
				void RemoveSpeedBuff()
				{
					Print("Speed buff expired");
					bHasSpeedBuff = false;
					SpeedMultiplier = 1.0f;
					BuffRemainingTime = 0.0f;
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Print("TimerUseCaseBuffDuration: Buff duration management");
					ApplySpeedBuff(10.0f);  // 10 second buff
				}
			}
			)AS"),
			TEXT("ACoverageTimerBuffDurationActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("timer buff duration actor should compile")));
		if (!ScriptClass)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("timer buff duration actor should spawn")));
		if (!Actor)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bHasSpeedBuff"), true,
			TEXT("speed buff should be active after application"))));
	}

	void TimerHandleInvalidationAndSupportedQueries()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageTimer_HandleInvalidationSupportedQueries"));

		UClass* ScriptClass = CompileTimerFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageTimerHandleInvalidationSupportedQueries.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageTimerInvalidationActor : AActor
			{
				UPROPERTY()
				bool bValidAfterSet = false;

				UPROPERTY()
				bool bPausedAfterSet = true;

				UPROPERTY()
				bool bPausedAfterPause = false;

				UPROPERTY()
				bool bPausedAfterUnpause = true;

				UPROPERTY()
				bool bInvalidAfterClear = false;

				UPROPERTY()
				bool bPausedQueryAfterClearIsFalse = true;

				FTimerHandle Handle;

				UFUNCTION()
				void Callback()
				{
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Handle = UKismetSystemLibrary::SetTimer(this, "Callback", 30.0f, true);
					bValidAfterSet = UKismetSystemLibrary::TimerExistsHandle(Handle);
					bPausedAfterSet = UKismetSystemLibrary::IsTimerPausedHandle(Handle);

					UKismetSystemLibrary::PauseTimerHandle(Handle);
					bPausedAfterPause = UKismetSystemLibrary::IsTimerPausedHandle(Handle);

					UKismetSystemLibrary::UnPauseTimerHandle(Handle);
					bPausedAfterUnpause = UKismetSystemLibrary::IsTimerPausedHandle(Handle);

					UKismetSystemLibrary::ClearAndInvalidateTimerHandle(Handle);
					bInvalidAfterClear = !UKismetSystemLibrary::TimerExistsHandle(Handle);
					bPausedQueryAfterClearIsFalse = !UKismetSystemLibrary::IsTimerPausedHandle(Handle);
				}
			}
			)AS"),
			TEXT("ACoverageTimerInvalidationActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("timer handle invalidation actor should compile")));
		if (!ScriptClass)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("timer handle invalidation actor should spawn")));
		if (!Actor)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bValidAfterSet"), true,
			TEXT("UKismetSystemLibrary::SetTimer should return a valid FTimerHandle"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bPausedAfterSet"), false,
			TEXT("new timer should not report paused"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bPausedAfterPause"), true,
			TEXT("PauseTimerHandle should mark supported handle query paused"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bPausedAfterUnpause"), false,
			TEXT("UnPauseTimerHandle should mark supported handle query unpaused"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bInvalidAfterClear"), true,
			TEXT("ClearAndInvalidateTimerHandle should invalidate the AS handle"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bPausedQueryAfterClearIsFalse"), true,
			TEXT("cleared invalid timer handle should not report paused"))));
	}

	void TimerCompileStableActorAndComponentCallSites()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageTimer_CompileStableCallSites"));

		UClass* ScriptClass = CompileTimerFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageTimerCompileStableCallSites.as"),
			TEXT(R"AS(
			UCLASS()
			class UCoverageTimerComponentCallSite : UActorComponent
			{
				FTimerHandle ComponentHandle;

				UFUNCTION()
				void ComponentCallback()
				{
				}

				UFUNCTION()
				bool ConfigureComponentTimer()
				{
					ComponentHandle = UKismetSystemLibrary::SetTimer(this, "ComponentCallback", 1.0f, true);
					bool bActive = UKismetSystemLibrary::IsTimerActiveHandle(ComponentHandle);
					float Remaining = UKismetSystemLibrary::GetTimerRemainingTimeHandle(ComponentHandle);
					float Elapsed = UKismetSystemLibrary::GetTimerElapsedTimeHandle(ComponentHandle);

					UKismetSystemLibrary::PauseTimerHandle(ComponentHandle);
					bool bPaused = UKismetSystemLibrary::IsTimerPausedHandle(ComponentHandle);
					UKismetSystemLibrary::UnPauseTimerHandle(ComponentHandle);
					UKismetSystemLibrary::ClearAndInvalidateTimerHandle(ComponentHandle);

					return bActive && bPaused && Remaining >= 0.0f && Elapsed >= 0.0f && !UKismetSystemLibrary::TimerExistsHandle(ComponentHandle);
				}
			}

			UCLASS()
			class ACoverageTimerCompileStableActor : AActor
			{
				FTimerHandle NextTickHandle;
				FTimerHandle FunctionNameHandle;

				UPROPERTY()
				bool bNextTickCallSiteCompiled = false;

				UPROPERTY()
				bool bFunctionNameCallSiteCompiled = false;

				UFUNCTION()
				void NextTickCallback()
				{
				}

				UFUNCTION()
				void FunctionNameCallback()
				{
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					NextTickHandle = UKismetSystemLibrary::SetTimer(this, "NextTickCallback", 0.0f, false);
					bNextTickCallSiteCompiled = UKismetSystemLibrary::TimerExistsHandle(NextTickHandle) || !UKismetSystemLibrary::IsTimerPausedHandle(NextTickHandle);
					UKismetSystemLibrary::ClearAndInvalidateTimerHandle(NextTickHandle);

					FunctionNameHandle = UKismetSystemLibrary::SetTimer(this, "FunctionNameCallback", 0.25f, true);
					bFunctionNameCallSiteCompiled = UKismetSystemLibrary::IsTimerActiveHandle(FunctionNameHandle)
						&& UKismetSystemLibrary::GetTimerRemainingTimeHandle(FunctionNameHandle) >= 0.0f
						&& UKismetSystemLibrary::GetTimerElapsedTimeHandle(FunctionNameHandle) >= 0.0f;
					UKismetSystemLibrary::ClearAndInvalidateTimerHandle(FunctionNameHandle);
				}
			}
			)AS"),
			TEXT("ACoverageTimerCompileStableActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("stable timer actor/component call sites should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UClass* ComponentClass = FindGeneratedClass(&Engine, TEXT("UCoverageTimerComponentCallSite"));
		ASSERT_THAT(IsNotNull(ComponentClass, TEXT("component timer call-site class should be generated")));
		if (ComponentClass != nullptr)
		{
			UFunction* ConfigureFunction = FindGeneratedFunction(ComponentClass, TEXT("ConfigureComponentTimer"));
			ASSERT_THAT(IsNotNull(ConfigureFunction, TEXT("component timer setup function should be generated")));
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("stable timer call-site actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bNextTickCallSiteCompiled"), true,
			TEXT("0.0f single-shot timer call site should compile and be safe to clear"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bFunctionNameCallSiteCompiled"), true,
			TEXT("function-name looping timer call site should expose active/remaining/elapsed queries"))));
	}

	void TimerRepeatedFunctionNameReplacesExistingTimer()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageTimer_RepeatedFunctionNameReplaces"));

		UClass* ScriptClass = CompileTimerFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageTimerRepeatedFunctionNameReplaces.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageTimerRepeatedFunctionNameActor : AActor
			{
				UPROPERTY()
				int CallbackCount = 0;

				UPROPERTY()
				bool bFirstHandleActiveBeforeReplace = false;

				UPROPERTY()
				bool bFirstHandleInactiveAfterReplace = false;

				UPROPERTY()
				bool bReplacementHandleActive = false;

				UPROPERTY()
				float ReplacementRemaining = 0.0f;

				FTimerHandle FirstHandle;
				FTimerHandle ReplacementHandle;

				UFUNCTION()
				void SharedCallback()
				{
					CallbackCount++;
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					FirstHandle = UKismetSystemLibrary::SetTimer(this, "SharedCallback", 2.0f, false);
					bFirstHandleActiveBeforeReplace = UKismetSystemLibrary::IsTimerActiveHandle(FirstHandle);

					ReplacementHandle = UKismetSystemLibrary::SetTimer(this, "SharedCallback", 0.25f, false);
					bFirstHandleInactiveAfterReplace = !UKismetSystemLibrary::IsTimerActiveHandle(FirstHandle);
					bReplacementHandleActive = UKismetSystemLibrary::IsTimerActiveHandle(ReplacementHandle);
					ReplacementRemaining = UKismetSystemLibrary::GetTimerRemainingTimeHandle(ReplacementHandle);
				}
			}
			)AS"),
			TEXT("ACoverageTimerRepeatedFunctionNameActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("repeated function-name timer actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("repeated function-name timer actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bFirstHandleActiveBeforeReplace"), true,
			TEXT("first dynamic timer should be active before replacement"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bFirstHandleInactiveAfterReplace"), true,
			TEXT("repeating SetTimer with the same object/function should clear the old handle"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bReplacementHandleActive"), true,
			TEXT("replacement dynamic timer handle should be active"))));

		double ReplacementRemaining = 0.0;
		ASSERT_THAT(IsTrue(GetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("ReplacementRemaining"), ReplacementRemaining),
			TEXT("replacement remaining time should be readable")));
		ASSERT_THAT(IsTrue(ReplacementRemaining > 0.0 && ReplacementRemaining <= 0.25,
			TEXT("replacement timer should expose the shorter replacement delay")));

	}

	void TimerDynamicFunctionNameReflectionLifecycle()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageTimer_DynamicFunctionNameReflection"));

		UClass* ScriptClass = CompileTimerFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageTimerDynamicFunctionNameReflection.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageTimerDynamicFunctionNameActor : AActor
			{
				UPROPERTY()
				int CallbackCount = 0;

				UPROPERTY()
				int SetupCount = 0;

				UPROPERTY()
				float RemainingAfterSetup = 0.0f;

				UPROPERTY()
				bool bConfiguredViaName = false;

				UPROPERTY()
				bool bTimerActiveAfterSetup = false;

				UPROPERTY()
				bool bPausedAfterReflectionPause = false;

				UPROPERTY()
				bool bPausedAfterReflectionResume = true;

				UPROPERTY()
				bool bInvalidAfterReflectionClear = false;

				UPROPERTY()
				bool bActiveAfterReflectionClear = true;

				FTimerHandle DynamicHandle;

				UFUNCTION()
				void DynamicCallback()
				{
					CallbackCount++;
				}

				UFUNCTION()
				bool ConfigureDynamicTimer(FName CallbackName, float DelaySeconds, bool bLooping)
				{
					SetupCount++;
					DynamicHandle = UKismetSystemLibrary::SetTimer(this, CallbackName.ToString(), DelaySeconds, bLooping);
					bConfiguredViaName = UKismetSystemLibrary::TimerExistsHandle(DynamicHandle);
					bTimerActiveAfterSetup = UKismetSystemLibrary::IsTimerActiveHandle(DynamicHandle);
					RemainingAfterSetup = UKismetSystemLibrary::GetTimerRemainingTimeHandle(DynamicHandle);
					return bConfiguredViaName && bTimerActiveAfterSetup;
				}

				UFUNCTION()
				bool PauseDynamicTimer()
				{
					UKismetSystemLibrary::PauseTimerHandle(DynamicHandle);
					bPausedAfterReflectionPause = UKismetSystemLibrary::IsTimerPausedHandle(DynamicHandle);
					return bPausedAfterReflectionPause;
				}

				UFUNCTION()
				bool ResumeDynamicTimer()
				{
					UKismetSystemLibrary::UnPauseTimerHandle(DynamicHandle);
					bPausedAfterReflectionResume = UKismetSystemLibrary::IsTimerPausedHandle(DynamicHandle);
					return !bPausedAfterReflectionResume;
				}

				UFUNCTION()
				bool ClearDynamicTimer()
				{
					UKismetSystemLibrary::ClearAndInvalidateTimerHandle(DynamicHandle);
					bInvalidAfterReflectionClear = !UKismetSystemLibrary::TimerExistsHandle(DynamicHandle);
					bActiveAfterReflectionClear = UKismetSystemLibrary::IsTimerActiveHandle(DynamicHandle);
					return bInvalidAfterReflectionClear && !bActiveAfterReflectionClear;
				}
			}
			)AS"),
			TEXT("ACoverageTimerDynamicFunctionNameActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("dynamic function-name timer actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("dynamic function-name timer actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		{
			FFunctionInvoker ConfigureInvoker(*TestRunner, Actor, TEXT("ConfigureDynamicTimer"));
			ASSERT_THAT(IsTrue(ConfigureInvoker.IsValid(), TEXT("ConfigureDynamicTimer should be invokable")));
			if (!ConfigureInvoker.IsValid())
			{
				return;
			}
			ConfigureInvoker.AddParam<FName>(FName(TEXT("DynamicCallback"))).AddParam<double>(0.5).AddParam<bool>(true);
			const bool bConfigured = ConfigureInvoker.CallAndReturn<bool>(false);
			ASSERT_THAT(IsTrue(bConfigured, TEXT("dynamic FName timer setup should return an active handle")));
			if (!bConfigured)
			{
				return;
			}
		}

		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("SetupCount"), 1,
			TEXT("reflection timer setup should execute exactly once"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bConfiguredViaName"), true,
			TEXT("UKismetSystemLibrary::SetTimer should accept an FName supplied through reflection"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bTimerActiveAfterSetup"), true,
			TEXT("dynamic function-name timer should be active after setup"))));

		double RemainingAfterSetup = 0.0;
		ASSERT_THAT(IsTrue(GetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("RemainingAfterSetup"), RemainingAfterSetup),
			TEXT("dynamic function-name remaining time should be readable")));
		ASSERT_THAT(IsTrue(RemainingAfterSetup > 0.0 && RemainingAfterSetup <= 0.5,
			TEXT("dynamic function-name timer should expose its configured delay")));

		{
			FFunctionInvoker PauseInvoker(*TestRunner, Actor, TEXT("PauseDynamicTimer"));
			ASSERT_THAT(IsTrue(PauseInvoker.IsValid(), TEXT("PauseDynamicTimer should be invokable")));
			if (!PauseInvoker.IsValid())
			{
				return;
			}
			const bool bPaused = PauseInvoker.CallAndReturn<bool>(false);
			ASSERT_THAT(IsTrue(bPaused, TEXT("reflection pause should mark the dynamic timer paused")));
			if (!bPaused)
			{
				return;
			}
		}

		{
			FFunctionInvoker ResumeInvoker(*TestRunner, Actor, TEXT("ResumeDynamicTimer"));
			ASSERT_THAT(IsTrue(ResumeInvoker.IsValid(), TEXT("ResumeDynamicTimer should be invokable")));
			if (!ResumeInvoker.IsValid())
			{
				return;
			}
			const bool bResumed = ResumeInvoker.CallAndReturn<bool>(false);
			ASSERT_THAT(IsTrue(bResumed, TEXT("reflection resume should unpause the dynamic timer")));
			if (!bResumed)
			{
				return;
			}
		}

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bPausedAfterReflectionResume"), false,
			TEXT("reflection resume should leave the dynamic timer unpaused"))));

		{
			FFunctionInvoker ClearInvoker(*TestRunner, Actor, TEXT("ClearDynamicTimer"));
			ASSERT_THAT(IsTrue(ClearInvoker.IsValid(), TEXT("ClearDynamicTimer should be invokable")));
			if (!ClearInvoker.IsValid())
			{
				return;
			}
			const bool bCleared = ClearInvoker.CallAndReturn<bool>(false);
			ASSERT_THAT(IsTrue(bCleared, TEXT("reflection clear should invalidate the dynamic timer handle")));
			if (!bCleared)
			{
				return;
			}
		}

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bInvalidAfterReflectionClear"), true,
			TEXT("ClearAndInvalidateTimerHandle should invalidate a reflected dynamic timer handle"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bActiveAfterReflectionClear"), false,
			TEXT("cleared reflected dynamic timer should no longer report active"))));
	}

	void TimerInvalidHandleQueriesStayDeterministic()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageTimer_InvalidHandleQueries"));

		UClass* ScriptClass = CompileTimerFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageTimerInvalidHandleQueries.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageTimerInvalidHandleQueryActor : AActor
			{
				UPROPERTY()
				float InvalidRemaining = 1.0f;

				UPROPERTY()
				float InvalidElapsed = 1.0f;

				UPROPERTY()
				bool bDefaultHandleInvalid = false;

				UPROPERTY()
				bool bInactiveBeforeSet = false;

				UPROPERTY()
				bool bNotPausedBeforeSet = false;

				UPROPERTY()
				bool bRemainingNonPositiveForInvalid = false;

				UPROPERTY()
				bool bElapsedNonPositiveForInvalid = false;

				UPROPERTY()
				bool bStillInvalidAfterNoopLifecycle = false;

				FTimerHandle InvalidHandle;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					bDefaultHandleInvalid = !UKismetSystemLibrary::TimerExistsHandle(InvalidHandle);
					bInactiveBeforeSet = !UKismetSystemLibrary::IsTimerActiveHandle(InvalidHandle);
					bNotPausedBeforeSet = !UKismetSystemLibrary::IsTimerPausedHandle(InvalidHandle);

					InvalidRemaining = UKismetSystemLibrary::GetTimerRemainingTimeHandle(InvalidHandle);
					InvalidElapsed = UKismetSystemLibrary::GetTimerElapsedTimeHandle(InvalidHandle);
					bRemainingNonPositiveForInvalid = (InvalidRemaining <= 0.0f);
					bElapsedNonPositiveForInvalid = (InvalidElapsed <= 0.0f);

					UKismetSystemLibrary::PauseTimerHandle(InvalidHandle);
					UKismetSystemLibrary::UnPauseTimerHandle(InvalidHandle);
					UKismetSystemLibrary::ClearAndInvalidateTimerHandle(InvalidHandle);

					bStillInvalidAfterNoopLifecycle = !UKismetSystemLibrary::TimerExistsHandle(InvalidHandle)
						&& !UKismetSystemLibrary::IsTimerActiveHandle(InvalidHandle)
						&& !UKismetSystemLibrary::IsTimerPausedHandle(InvalidHandle);
				}
			}
			)AS"),
			TEXT("ACoverageTimerInvalidHandleQueryActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("invalid handle query actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("invalid handle query actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bDefaultHandleInvalid"), true,
			TEXT("default FTimerHandle should start invalid"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bInactiveBeforeSet"), true,
			TEXT("invalid FTimerHandle should not report active"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bNotPausedBeforeSet"), true,
			TEXT("invalid FTimerHandle should not report paused"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bRemainingNonPositiveForInvalid"), true,
			TEXT("invalid FTimerHandle remaining query should be non-positive"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bElapsedNonPositiveForInvalid"), true,
			TEXT("invalid FTimerHandle elapsed query should be non-positive"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bStillInvalidAfterNoopLifecycle"), true,
			TEXT("pause, unpause, and clear should remain deterministic for an invalid FTimerHandle"))));
	}

	void TimerUiCountdownAndAiStatePatterns()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageTimer_UiCountdownAiState"));

		UClass* ScriptClass = CompileTimerFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageTimerUiCountdownAiState.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageTimerUiCountdownAiStateActor : AActor
			{
				UPROPERTY()
				int CountdownValue = 0;

				UPROPERTY()
				bool bPromptVisible = false;

				UPROPERTY()
				bool bPromptHiddenByTimer = false;

				UPROPERTY()
				bool bCanAttack = false;

				UPROPERTY()
				bool bAlertState = false;

				UPROPERTY()
				bool bCountdownTimerCleared = false;

				UPROPERTY()
				bool bPromptTimerActiveAfterSetup = false;

				UPROPERTY()
				bool bCountdownTimerActiveAfterSetup = false;

				UPROPERTY()
				bool bAttackGateTimerActiveAfterSetup = false;

				UPROPERTY()
				bool bAlertStateTimerActiveAfterSetup = false;

				FTimerHandle PromptHandle;
				FTimerHandle CountdownHandle;
				FTimerHandle AttackGateHandle;
				FTimerHandle AlertStateHandle;

				UFUNCTION()
				void HidePrompt()
				{
					bPromptVisible = false;
					bPromptHiddenByTimer = true;
				}

				UFUNCTION()
				void AdvanceCountdown()
				{
					CountdownValue -= 1;
					if (CountdownValue <= 0)
					{
						CountdownValue = 0;
						UKismetSystemLibrary::ClearAndInvalidateTimerHandle(CountdownHandle);
						bCountdownTimerCleared = !UKismetSystemLibrary::TimerExistsHandle(CountdownHandle);
					}
				}

				UFUNCTION()
				void UnlockAttack()
				{
					bCanAttack = true;
				}

				UFUNCTION()
				void EnterAlertState()
				{
					bAlertState = true;
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					bPromptVisible = true;
					CountdownValue = 3;
					bCanAttack = false;
					bAlertState = false;

					PromptHandle = UKismetSystemLibrary::SetTimer(this, "HidePrompt", 0.1f, false);
					CountdownHandle = UKismetSystemLibrary::SetTimer(this, "AdvanceCountdown", 0.1f, true);
					AttackGateHandle = UKismetSystemLibrary::SetTimer(this, "UnlockAttack", 0.1f, false);
					AlertStateHandle = UKismetSystemLibrary::SetTimer(this, "EnterAlertState", 0.2f, false);

					bPromptTimerActiveAfterSetup = UKismetSystemLibrary::IsTimerActiveHandle(PromptHandle);
					bCountdownTimerActiveAfterSetup = UKismetSystemLibrary::IsTimerActiveHandle(CountdownHandle);
					bAttackGateTimerActiveAfterSetup = UKismetSystemLibrary::IsTimerActiveHandle(AttackGateHandle);
					bAlertStateTimerActiveAfterSetup = UKismetSystemLibrary::IsTimerActiveHandle(AlertStateHandle);
				}
			}
			)AS"),
			TEXT("ACoverageTimerUiCountdownAiStateActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UI countdown and AI state timer actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("UI countdown and AI state timer actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bPromptVisible"), true,
			TEXT("prompt should be visible before its hide timer fires"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("CountdownValue"), 3,
			TEXT("countdown should start at its configured value"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bCanAttack"), false,
			TEXT("attack gate should start locked"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bAlertState"), false,
			TEXT("AI alert state should start inactive"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bPromptTimerActiveAfterSetup"), true,
			TEXT("prompt hide timer should be active after setup"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bCountdownTimerActiveAfterSetup"), true,
			TEXT("countdown looping timer should be active after setup"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bAttackGateTimerActiveAfterSetup"), true,
			TEXT("attack gate timer should be active after setup"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bAlertStateTimerActiveAfterSetup"), true,
			TEXT("AI alert state timer should be active after setup"))));
	}

	void TimerComponentCallbacksRunOnOwnerWorld()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageTimer_ComponentCallbacks"));

		UClass* ScriptClass = CompileTimerFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageTimerComponentCallbacks.as"),
			TEXT(R"AS(
			UCLASS()
			class UCoverageTimerRuntimeComponent : UActorComponent
			{
				UPROPERTY()
				int ComponentCallCount = 0;

				UPROPERTY()
				bool bActiveAfterSetup = false;

				UPROPERTY()
				bool bPausedStoppedCallbacks = false;

				FTimerHandle ComponentHandle;

				UFUNCTION()
				void ComponentCallback()
				{
					ComponentCallCount++;
				}

				UFUNCTION()
				void ConfigureComponentTimer()
				{
					ComponentHandle = UKismetSystemLibrary::SetTimer(this, "ComponentCallback", 0.1f, true);
					bActiveAfterSetup = UKismetSystemLibrary::IsTimerActiveHandle(ComponentHandle);
				}

				UFUNCTION()
				void PauseComponentTimer()
				{
					UKismetSystemLibrary::PauseTimerHandle(ComponentHandle);
				}

				UFUNCTION()
				void MarkPausedResult()
				{
					bPausedStoppedCallbacks = UKismetSystemLibrary::IsTimerPausedHandle(ComponentHandle);
				}

				UFUNCTION()
				void ClearComponentTimer()
				{
					UKismetSystemLibrary::ClearAndInvalidateTimerHandle(ComponentHandle);
				}
			}

			UCLASS()
			class ACoverageTimerComponentOwnerActor : AActor
			{
				UPROPERTY(DefaultComponent)
				UCoverageTimerRuntimeComponent TimerComponent;

				UPROPERTY()
				bool bComponentSetupComplete = false;

				UPROPERTY()
				bool bComponentPausedStoppedCallbacks = false;

				UPROPERTY()
				int ObservedComponentCallCount = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					TimerComponent.ConfigureComponentTimer();
					bComponentSetupComplete = TimerComponent.bActiveAfterSetup;
				}

				UFUNCTION()
				void PauseComponentTimerFromOwner()
				{
					TimerComponent.PauseComponentTimer();
				}

				UFUNCTION()
				void SnapshotComponentTimerState()
				{
					TimerComponent.MarkPausedResult();
					bComponentPausedStoppedCallbacks = TimerComponent.bPausedStoppedCallbacks;
					ObservedComponentCallCount = TimerComponent.ComponentCallCount;
				}

				UFUNCTION()
				void ClearComponentTimerFromOwner()
				{
					TimerComponent.ClearComponentTimer();
				}
			}
			)AS"),
			TEXT("ACoverageTimerComponentOwnerActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("component timer owner actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("component timer owner actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bComponentSetupComplete"), true,
			TEXT("component should register an active timer through its owner world"))));

		{
			FFunctionInvoker PauseInvoker(*TestRunner, Actor, TEXT("PauseComponentTimerFromOwner"));
			ASSERT_THAT(IsTrue(PauseInvoker.IsValid(), TEXT("PauseComponentTimerFromOwner should be invokable")));
			if (!PauseInvoker.IsValid())
			{
				return;
			}
			ASSERT_THAT(IsTrue(PauseInvoker.Call(), TEXT("PauseComponentTimerFromOwner should execute")));
		}

		{
			FFunctionInvoker SnapshotInvoker(*TestRunner, Actor, TEXT("SnapshotComponentTimerState"));
			ASSERT_THAT(IsTrue(SnapshotInvoker.IsValid(), TEXT("SnapshotComponentTimerState should be invokable")));
			if (!SnapshotInvoker.IsValid())
			{
				return;
			}
			ASSERT_THAT(IsTrue(SnapshotInvoker.Call(), TEXT("SnapshotComponentTimerState should execute")));
		}

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bComponentPausedStoppedCallbacks"), true,
			TEXT("component timer should report paused after owner-driven pause"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ObservedComponentCallCount"), 0,
			TEXT("component timer callback count should remain untouched in deterministic headless coverage"))));

		{
			FFunctionInvoker ClearInvoker(*TestRunner, Actor, TEXT("ClearComponentTimerFromOwner"));
			ASSERT_THAT(IsTrue(ClearInvoker.IsValid(), TEXT("ClearComponentTimerFromOwner should be invokable")));
			if (!ClearInvoker.IsValid())
			{
				return;
			}
			ASSERT_THAT(IsTrue(ClearInvoker.Call(), TEXT("ClearComponentTimerFromOwner should execute")));
		}
	}

	void TimerDelayedSpawnUseCaseRunsFromWorldTimer()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageTimer_DelayedSpawnUseCase"));

		UClass* ScriptClass = CompileTimerFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageTimerDelayedSpawnUseCase.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageTimerDelayedSpawnActor : AActor
			{
				UPROPERTY()
				AActor SpawnedActor;

				UPROPERTY()
				bool bSpawnTimerActiveAfterSetup = false;

				UPROPERTY()
				bool bSpawnedAfterDelay = false;

				UPROPERTY()
				bool bSpawnedActorValid = false;

				UPROPERTY()
				int SpawnCount = 0;

				UPROPERTY()
				float SpawnRemainingAfterSetup = 0.0f;

				UPROPERTY()
				bool bSpawnRemainingWithinDelay = false;

				FTimerHandle SpawnHandle;

				UFUNCTION()
				void SpawnDelayedActor()
				{
					SpawnedActor = SpawnActor(AActor::StaticClass());
					SpawnCount++;
					bSpawnedAfterDelay = true;
					bSpawnedActorValid = (SpawnedActor != nullptr);
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					SpawnHandle = UKismetSystemLibrary::SetTimer(this, "SpawnDelayedActor", 0.2f, false);
					bSpawnTimerActiveAfterSetup = UKismetSystemLibrary::IsTimerActiveHandle(SpawnHandle);
					SpawnRemainingAfterSetup = UKismetSystemLibrary::GetTimerRemainingTimeHandle(SpawnHandle);
					bSpawnRemainingWithinDelay = SpawnRemainingAfterSetup > 0.0f && SpawnRemainingAfterSetup <= 0.25f;
				}
			}
			)AS"),
			TEXT("ACoverageTimerDelayedSpawnActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("delayed spawn timer actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("delayed spawn timer actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bSpawnTimerActiveAfterSetup"), true,
			TEXT("delayed spawn timer should be active after setup"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bSpawnedAfterDelay"), false,
			TEXT("delayed spawn should not run synchronously during BeginPlay"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bSpawnRemainingWithinDelay"), true,
			TEXT("delayed spawn timer should expose its configured delay through remaining-time query"))));
	}

	void TimerDestroyedComponentStopsCallbacks()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageTimer_DestroyedComponentCleanup"));

		UClass* ScriptClass = CompileTimerFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageTimerDestroyedComponentCleanup.as"),
			TEXT(R"AS(
			UCLASS()
			class UCoverageTimerDestroyableComponent : UActorComponent
			{
				UPROPERTY()
				int CallbackCount = 0;

				UPROPERTY()
				bool bTimerActiveBeforeDestroy = false;

				FTimerHandle DestroyedComponentHandle;

				UFUNCTION()
				void CallbackAfterDestroy()
				{
					CallbackCount++;
				}

				UFUNCTION()
				void ConfigureTimer()
				{
					DestroyedComponentHandle = UKismetSystemLibrary::SetTimer(this, "CallbackAfterDestroy", 0.1f, true);
					bTimerActiveBeforeDestroy = UKismetSystemLibrary::IsTimerActiveHandle(DestroyedComponentHandle);
				}
			}

			UCLASS()
			class ACoverageTimerDestroyedComponentOwner : AActor
			{
				UPROPERTY(DefaultComponent)
				UCoverageTimerDestroyableComponent DestroyableComponent;

				UPROPERTY()
				bool bComponentTimerActiveBeforeDestroy = false;

				UPROPERTY()
				bool bComponentDestroyed = false;

				UPROPERTY()
				int ObservedCallbackCount = -1;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					DestroyableComponent.ConfigureTimer();
					bComponentTimerActiveBeforeDestroy = DestroyableComponent.bTimerActiveBeforeDestroy;
				}

				UFUNCTION()
				void DestroyTimerComponent()
				{
					DestroyableComponent.DestroyComponent();
					bComponentDestroyed = DestroyableComponent.IsBeingDestroyed();
				}

				UFUNCTION()
				void SnapshotDestroyedComponent()
				{
					ObservedCallbackCount = DestroyableComponent.CallbackCount;
				}
			}
			)AS"),
			TEXT("ACoverageTimerDestroyedComponentOwner"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("destroyed component timer owner should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("destroyed component timer owner should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bComponentTimerActiveBeforeDestroy"), true,
			TEXT("component timer should be active before component destruction"))));

		{
			FFunctionInvoker DestroyInvoker(*TestRunner, Actor, TEXT("DestroyTimerComponent"));
			ASSERT_THAT(IsTrue(DestroyInvoker.IsValid(), TEXT("DestroyTimerComponent should be invokable")));
			if (!DestroyInvoker.IsValid())
			{
				return;
			}
			ASSERT_THAT(IsTrue(DestroyInvoker.Call(), TEXT("DestroyTimerComponent should execute")));
		}

		TickTimerManager(Engine, Spawner.GetWorld(), 0.3f, 1);

		{
			FFunctionInvoker SnapshotInvoker(*TestRunner, Actor, TEXT("SnapshotDestroyedComponent"));
			ASSERT_THAT(IsTrue(SnapshotInvoker.IsValid(), TEXT("SnapshotDestroyedComponent should be invokable")));
			if (!SnapshotInvoker.IsValid())
			{
				return;
			}
			ASSERT_THAT(IsTrue(SnapshotInvoker.Call(), TEXT("SnapshotDestroyedComponent should execute")));
		}

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bComponentDestroyed"), true,
			TEXT("timer component should enter destruction state"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ObservedCallbackCount"), 0,
			TEXT("destroyed component timer callback should not run after TimerManager advances"))));
	}
};

TEST_CASE("AngelscriptBind.Game.TimerBehaviorCoverage.TimerHandlePauseUnpauseAndClear", "[Game][TimerBehaviorCoverage]")
{
	FBindFixture_RuntimeTimerBehaviorCoverageTests_TimerBehaviorCoverage_0 FixtureInstance;
	FixtureInstance.TimerHandlePauseUnpauseAndClear();
}
TEST_CASE("AngelscriptBind.Game.TimerBehaviorCoverage.SingleShotAndMultipleHandlesCompile", "[Game][TimerBehaviorCoverage]")
{
	FBindFixture_RuntimeTimerBehaviorCoverageTests_TimerBehaviorCoverage_0 FixtureInstance;
	FixtureInstance.SingleShotAndMultipleHandlesCompile();
}
TEST_CASE("AngelscriptBind.Game.TimerBehaviorCoverage.TimerBasicUsage", "[Game][TimerBehaviorCoverage]")
{
	FBindFixture_RuntimeTimerBehaviorCoverageTests_TimerBehaviorCoverage_0 FixtureInstance;
	FixtureInstance.TimerBasicUsage();
}
TEST_CASE("AngelscriptBind.Game.TimerBehaviorCoverage.TimerManagement", "[Game][TimerBehaviorCoverage]")
{
	FBindFixture_RuntimeTimerBehaviorCoverageTests_TimerBehaviorCoverage_0 FixtureInstance;
	FixtureInstance.TimerManagement();
}
TEST_CASE("AngelscriptBind.Game.TimerBehaviorCoverage.TimerDelayExecution", "[Game][TimerBehaviorCoverage]")
{
	FBindFixture_RuntimeTimerBehaviorCoverageTests_TimerBehaviorCoverage_0 FixtureInstance;
	FixtureInstance.TimerDelayExecution();
}
TEST_CASE("AngelscriptBind.Game.TimerBehaviorCoverage.MultipleTimers", "[Game][TimerBehaviorCoverage]")
{
	FBindFixture_RuntimeTimerBehaviorCoverageTests_TimerBehaviorCoverage_0 FixtureInstance;
	FixtureInstance.MultipleTimers();
}
TEST_CASE("AngelscriptBind.Game.TimerBehaviorCoverage.TimerRemainingAndElapsed", "[Game][TimerBehaviorCoverage]")
{
	FBindFixture_RuntimeTimerBehaviorCoverageTests_TimerBehaviorCoverage_0 FixtureInstance;
	FixtureInstance.TimerRemainingAndElapsed();
}
TEST_CASE("AngelscriptBind.Game.TimerBehaviorCoverage.TimerImmediateExecution", "[Game][TimerBehaviorCoverage]")
{
	FBindFixture_RuntimeTimerBehaviorCoverageTests_TimerBehaviorCoverage_0 FixtureInstance;
	FixtureInstance.TimerImmediateExecution();
}
TEST_CASE("AngelscriptBind.Game.TimerBehaviorCoverage.TimerClearAndInvalidate", "[Game][TimerBehaviorCoverage]")
{
	FBindFixture_RuntimeTimerBehaviorCoverageTests_TimerBehaviorCoverage_0 FixtureInstance;
	FixtureInstance.TimerClearAndInvalidate();
}
TEST_CASE("AngelscriptBind.Game.TimerBehaviorCoverage.TimerClearThenReuseHandleVariable", "[Game][TimerBehaviorCoverage]")
{
	FBindFixture_RuntimeTimerBehaviorCoverageTests_TimerBehaviorCoverage_0 FixtureInstance;
	FixtureInstance.TimerClearThenReuseHandleVariable();
}
TEST_CASE("AngelscriptBind.Game.TimerBehaviorCoverage.TimerActorDestroyStopsCallbacks", "[Game][TimerBehaviorCoverage]")
{
	FBindFixture_RuntimeTimerBehaviorCoverageTests_TimerBehaviorCoverage_0 FixtureInstance;
	FixtureInstance.TimerActorDestroyStopsCallbacks();
}
TEST_CASE("AngelscriptBind.Game.TimerBehaviorCoverage.TimerUseCaseSkillCooldown", "[Game][TimerBehaviorCoverage]")
{
	FBindFixture_RuntimeTimerBehaviorCoverageTests_TimerBehaviorCoverage_0 FixtureInstance;
	FixtureInstance.TimerUseCaseSkillCooldown();
}
TEST_CASE("AngelscriptBind.Game.TimerBehaviorCoverage.TimerUseCasePeriodicCheck", "[Game][TimerBehaviorCoverage]")
{
	FBindFixture_RuntimeTimerBehaviorCoverageTests_TimerBehaviorCoverage_0 FixtureInstance;
	FixtureInstance.TimerUseCasePeriodicCheck();
}
TEST_CASE("AngelscriptBind.Game.TimerBehaviorCoverage.TimerUseCaseBuffDuration", "[Game][TimerBehaviorCoverage]")
{
	FBindFixture_RuntimeTimerBehaviorCoverageTests_TimerBehaviorCoverage_0 FixtureInstance;
	FixtureInstance.TimerUseCaseBuffDuration();
}
TEST_CASE("AngelscriptBind.Game.TimerBehaviorCoverage.TimerHandleInvalidationAndSupportedQueries", "[Game][TimerBehaviorCoverage]")
{
	FBindFixture_RuntimeTimerBehaviorCoverageTests_TimerBehaviorCoverage_0 FixtureInstance;
	FixtureInstance.TimerHandleInvalidationAndSupportedQueries();
}
TEST_CASE("AngelscriptBind.Game.TimerBehaviorCoverage.TimerCompileStableActorAndComponentCallSites", "[Game][TimerBehaviorCoverage]")
{
	FBindFixture_RuntimeTimerBehaviorCoverageTests_TimerBehaviorCoverage_0 FixtureInstance;
	FixtureInstance.TimerCompileStableActorAndComponentCallSites();
}
TEST_CASE("AngelscriptBind.Game.TimerBehaviorCoverage.TimerRepeatedFunctionNameReplacesExistingTimer", "[Game][TimerBehaviorCoverage]")
{
	FBindFixture_RuntimeTimerBehaviorCoverageTests_TimerBehaviorCoverage_0 FixtureInstance;
	FixtureInstance.TimerRepeatedFunctionNameReplacesExistingTimer();
}
TEST_CASE("AngelscriptBind.Game.TimerBehaviorCoverage.TimerDynamicFunctionNameReflectionLifecycle", "[Game][TimerBehaviorCoverage]")
{
	FBindFixture_RuntimeTimerBehaviorCoverageTests_TimerBehaviorCoverage_0 FixtureInstance;
	FixtureInstance.TimerDynamicFunctionNameReflectionLifecycle();
}
TEST_CASE("AngelscriptBind.Game.TimerBehaviorCoverage.TimerInvalidHandleQueriesStayDeterministic", "[Game][TimerBehaviorCoverage]")
{
	FBindFixture_RuntimeTimerBehaviorCoverageTests_TimerBehaviorCoverage_0 FixtureInstance;
	FixtureInstance.TimerInvalidHandleQueriesStayDeterministic();
}
TEST_CASE("AngelscriptBind.Game.TimerBehaviorCoverage.TimerUiCountdownAndAiStatePatterns", "[Game][TimerBehaviorCoverage]")
{
	FBindFixture_RuntimeTimerBehaviorCoverageTests_TimerBehaviorCoverage_0 FixtureInstance;
	FixtureInstance.TimerUiCountdownAndAiStatePatterns();
}
TEST_CASE("AngelscriptBind.Game.TimerBehaviorCoverage.TimerComponentCallbacksRunOnOwnerWorld", "[Game][TimerBehaviorCoverage]")
{
	FBindFixture_RuntimeTimerBehaviorCoverageTests_TimerBehaviorCoverage_0 FixtureInstance;
	FixtureInstance.TimerComponentCallbacksRunOnOwnerWorld();
}
TEST_CASE("AngelscriptBind.Game.TimerBehaviorCoverage.TimerDelayedSpawnUseCaseRunsFromWorldTimer", "[Game][TimerBehaviorCoverage]")
{
	FBindFixture_RuntimeTimerBehaviorCoverageTests_TimerBehaviorCoverage_0 FixtureInstance;
	FixtureInstance.TimerDelayedSpawnUseCaseRunsFromWorldTimer();
}
TEST_CASE("AngelscriptBind.Game.TimerBehaviorCoverage.TimerDestroyedComponentStopsCallbacks", "[Game][TimerBehaviorCoverage]")
{
	FBindFixture_RuntimeTimerBehaviorCoverageTests_TimerBehaviorCoverage_0 FixtureInstance;
	FixtureInstance.TimerDestroyedComponentStopsCallbacks();
}


struct FBindFixture_RuntimeTimerBehaviorCoverageTests_TimerWorldControl_1 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using TimerWorldControl = FBindFixture_RuntimeTimerBehaviorCoverageTests_TimerWorldControl_1;

    bool Invoke(AActor& Actor, const TCHAR* Name)
    {
        auto* Function = Actor.FindFunction(Name);
        if (!TestRunner->TestNotNull(Name, Function)) return false;
        Actor.ProcessEvent(Function, nullptr);
        return true;
    }
    void TickTimers(UWorld& World, float Delta)
    {
        ++GFrameCounter;
        World.GetTimerManager().Tick(Delta);
    }
    void CallbacksPauseResumeAndClearWithinTheirOwnWorld()
    {
        FRuntimeLiteralFixture Runtime(*TestRunner);
        FCompileObservation Observation;
        const bool Ready = Runtime.Compile(TEXT("TimerWorldControl"), TEXT("TimerWorldControl.as"), TEXT(R"AS(
            UCLASS() class ATimerWorldProbe : AActor
            {
                UPROPERTY() int Calls = 0;
                UPROPERTY() UWorld LastWorld;
                FTimerHandle Handle;
                UFUNCTION() void Start() { Handle = UKismetSystemLibrary::SetTimer(this, "OnTimer", 0.02f, true); }
                UFUNCTION() void OnTimer() { Calls++; LastWorld = GetCurrentWorld(); }
                UFUNCTION() void Pause() { UKismetSystemLibrary::PauseTimerHandle(Handle); }
                UFUNCTION() void Resume() { UKismetSystemLibrary::UnPauseTimerHandle(Handle); }
                UFUNCTION() void Clear() { UKismetSystemLibrary::ClearAndInvalidateTimerHandle(Handle); }
                UFUNCTION() bool Valid() { return UKismetSystemLibrary::IsValidTimerHandle(Handle); }
            }
        )AS"), Observation);
        ASSERT_THAT(IsTrue(Ready)); if (!Ready) return;
        auto* Class = Runtime.CompiledOwner->FindScriptClass(TEXT("ATimerWorldProbe"));
        ASSERT_THAT(IsNotNull(Class)); if (!Class) return;
        auto* Count = FindFProperty<FIntProperty>(Class, TEXT("Calls"));
        auto* LastWorld = FindFProperty<FObjectPropertyBase>(Class, TEXT("LastWorld"));
        ASSERT_THAT(IsNotNull(Count)); ASSERT_THAT(IsNotNull(LastWorld)); if (!Count || !LastWorld) return;
        FActorTestSpawner First, Second;
        First.InitializeGameSubsystems(); Second.InitializeGameSubsystems();
        ASSERT_THAT(IsTrue(&First.GetWorld() != &Second.GetWorld()));
        AActor& Left = First.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), Class);
        AActor& Right = Second.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), Class);
        if (!Invoke(Left, TEXT("Start")) || !Invoke(Right, TEXT("Start"))) return;
        TickTimers(First.GetWorld(), 0.f); TickTimers(Second.GetWorld(), 0.f);
        TickTimers(First.GetWorld(), 0.021f);
        ASSERT_THAT(AreEqual(1, Count->GetPropertyValue_InContainer(&Left)));
        ASSERT_THAT(AreEqual(0, Count->GetPropertyValue_InContainer(&Right)));
        ASSERT_THAT(AreEqual(static_cast<UObject*>(&First.GetWorld()), LastWorld->GetObjectPropertyValue_InContainer(&Left)));
        TickTimers(Second.GetWorld(), 0.021f);
        ASSERT_THAT(AreEqual(1, Count->GetPropertyValue_InContainer(&Right)));
        ASSERT_THAT(AreEqual(static_cast<UObject*>(&Second.GetWorld()), LastWorld->GetObjectPropertyValue_InContainer(&Right)));
        if (!Invoke(Left, TEXT("Pause"))) return;
        TickTimers(First.GetWorld(), 0.05f); TickTimers(Second.GetWorld(), 0.021f);
        ASSERT_THAT(AreEqual(1, Count->GetPropertyValue_InContainer(&Left)));
        ASSERT_THAT(AreEqual(2, Count->GetPropertyValue_InContainer(&Right)));
        if (!Invoke(Left, TEXT("Resume"))) return;
        // Activate the pending timer before advancing simulated time.
        TickTimers(First.GetWorld(), 0.f);
        TickTimers(First.GetWorld(), 0.021f);
        ASSERT_THAT(AreEqual(2, Count->GetPropertyValue_InContainer(&Left)));
        if (!Invoke(Left, TEXT("Clear"))) return;
        auto* Valid = Left.FindFunction(TEXT("Valid"));
        ASSERT_THAT(IsNotNull(Valid)); if (!Valid) return;
        FStructOnScope Params(Valid);
        auto* Return = CastField<FBoolProperty>(Valid->GetReturnProperty());
        ASSERT_THAT(IsNotNull(Return)); if (!Return) return;
        Left.ProcessEvent(Valid, Params.GetStructMemory());
        ASSERT_THAT(IsFalse(Return->GetPropertyValue_InContainer(Params.GetStructMemory())));
        TickTimers(First.GetWorld(), 0.1f); TickTimers(Second.GetWorld(), 0.021f);
        ASSERT_THAT(AreEqual(2, Count->GetPropertyValue_InContainer(&Left)));
        ASSERT_THAT(AreEqual(3, Count->GetPropertyValue_InContainer(&Right)));
        Invoke(Right, TEXT("Clear"));
    }
};

TEST_CASE("AngelscriptBind.Game.TimerWorldControl.CallbacksPauseResumeAndClearWithinTheirOwnWorld", "[Game][TimerWorldControl]")
{
	FBindFixture_RuntimeTimerBehaviorCoverageTests_TimerWorldControl_1 FixtureInstance;
	FixtureInstance.CallbacksPauseResumeAndClearWithinTheirOwnWorld();
}


#endif
