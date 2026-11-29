#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/StructOnScope.h"
#include "Async/TaskGraphInterfaces.h"
#include "Containers/Ticker.h"
#include "Engine/StaticMesh.h"
#include "HAL/PlatformProcess.h"
#include "UObject/SoftObjectPtr.h"
#include "UObject/GarbageCollection.h"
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

#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
using namespace AngelscriptTestPropertyPaths;
using namespace AngelscriptStructMemberAccess;

struct FBindFixture_RuntimeWeakReferenceCoverageTests_WeakReferenceCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using WeakReferenceCoverage = FBindFixture_RuntimeWeakReferenceCoverageTests_WeakReferenceCoverage_0;

    static UClass* CompileReferenceFixture(FAutomationTestBase& Test, FRuntimeLiteralFixture& Runtime,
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

	void WeakObjectPtrBasics()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		static const FName ModuleName(TEXT("ASCoverageWeakRef_Basics"));

		UClass* ScriptClass = CompileReferenceFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageWeakRefBasics.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageWeakRefBasicsActor : AActor
			{
				UPROPERTY()
				bool DeclarationWorked = false;

				UPROPERTY()
				bool AssignmentWorked = false;

				UPROPERTY()
				bool IsValidWorked = false;

				UPROPERTY()
				bool GetWorked = false;

				UPROPERTY()
				bool NullAssignmentWorked = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Test declaration
					TWeakObjectPtr<AActor> WeakActor;
					DeclarationWorked = true;

					// Test null by default
					if (!WeakActor.IsValid())
					{
						IsValidWorked = true;
					}

					// Test assignment from strong reference
					WeakActor = this;
					if (WeakActor.IsValid())
					{
						AssignmentWorked = true;
					}

					// Test Get() method
					AActor Retrieved = WeakActor.Get();
					if (Retrieved == this)
					{
						GetWorked = true;
					}

					// Test assignment to null
					WeakActor = nullptr;
					if (!WeakActor.IsValid())
					{
						NullAssignmentWorked = true;
					}
				}
			}
			)AS"),
			TEXT("ACoverageWeakRefBasicsActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Weak-ref-basics actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Weak-ref-basics actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("DeclarationWorked"), true, TEXT("TWeakObjectPtr declaration should work"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("AssignmentWorked"), true, TEXT("TWeakObjectPtr assignment should work"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("IsValidWorked"), true, TEXT("TWeakObjectPtr IsValid should work"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("GetWorked"), true, TEXT("TWeakObjectPtr Get should work"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("NullAssignmentWorked"), true, TEXT("TWeakObjectPtr assignment to null should work"))));
	}

	void WeakObjectPtrInvalidation()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		static const FName ModuleName(TEXT("ASCoverageWeakRef_Invalidation"));

		UClass* ScriptClass = CompileReferenceFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageWeakRefInvalidation.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageWeakRefInvalidationActor : AActor
			{
				UPROPERTY()
				TWeakObjectPtr<AActor> WeakTarget;

				UPROPERTY()
				bool InitiallyValid = false;

				UPROPERTY()
				bool InvalidAfterDestroy = false;

				UPROPERTY()
				bool GetReturnsNull = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Spawn a temporary actor
					AActor TempActor = SpawnActor(AActor::StaticClass());

					// Assign to weak pointer
					WeakTarget = TempActor;

					// Check initially valid
					if (WeakTarget.IsValid())
					{
						InitiallyValid = true;
					}

					// Destroy the actor
					TempActor.DestroyActor();

					// Check that weak pointer is now invalid
					if (!WeakTarget.IsValid())
					{
						InvalidAfterDestroy = true;
					}

					// Check that Get returns null
					AActor Retrieved = WeakTarget.Get();
					if (Retrieved == nullptr)
					{
						GetReturnsNull = true;
					}
				}
			}
			)AS"),
			TEXT("ACoverageWeakRefInvalidationActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Weak-ref-invalidation actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Weak-ref-invalidation actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		// Tick to allow destruction and deferred check
		TickWorld(Engine, Spawner.GetWorld(), 0.0f, 2);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("InitiallyValid"), true, TEXT("Weak pointer should be initially valid"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("InvalidAfterDestroy"), true, TEXT("Weak pointer should be invalid after object destruction"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("GetReturnsNull"), true, TEXT("Get should return null after destruction"))));
	}

	void WeakObjectPtrAsProperty()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		static const FName ModuleName(TEXT("ASCoverageWeakRef_Property"));

		UClass* ScriptClass = CompileReferenceFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageWeakRefProperty.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageWeakRefPropertyActor : AActor
			{
				UPROPERTY(EditAnywhere)
				TWeakObjectPtr<AActor> WeakTarget;

				UPROPERTY(BlueprintReadWrite)
				TWeakObjectPtr<APawn> WeakPawn;

				UPROPERTY()
				bool PropertiesAssigned = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					WeakTarget = this;
					WeakPawn = Cast<APawn>(SpawnActor(APawn::StaticClass()));

					if (WeakTarget.IsValid() && WeakPawn.IsValid())
					{
						PropertiesAssigned = true;
					}
				}
			}
			)AS"),
			TEXT("ACoverageWeakRefPropertyActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Weak-ref-property actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		// Check that properties exist
		const FProperty* WeakTargetProp = ScriptClass->FindPropertyByName(FName(TEXT("WeakTarget")));
		ASSERT_THAT(IsNotNull(WeakTargetProp, TEXT("WeakTarget property should exist")));
		if (WeakTargetProp == nullptr)
		{
			return;
		}

		const FProperty* WeakPawnProp = ScriptClass->FindPropertyByName(FName(TEXT("WeakPawn")));
		ASSERT_THAT(IsNotNull(WeakPawnProp, TEXT("WeakPawn property should exist")));
		if (WeakPawnProp == nullptr)
		{
			return;
		}

		// Check specifiers are applied
		ASSERT_THAT(IsTrue(WeakTargetProp->HasAnyPropertyFlags(CPF_Edit), TEXT("EditAnywhere should set CPF_Edit on weak ref")));
		ASSERT_THAT(IsTrue(WeakPawnProp->HasAnyPropertyFlags(CPF_BlueprintVisible), TEXT("BlueprintReadWrite should set CPF_BlueprintVisible on weak ref")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Weak-ref-property actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("PropertiesAssigned"), true, TEXT("Weak pointer properties should be assignable"))));
	}

	void TSubclassOfBasics()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		static const FName ModuleName(TEXT("ASCoverageSubclassOf_Basics"));

		UClass* ScriptClass = CompileReferenceFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageSubclassOfBasics.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageSubclassOfBasicsActor : AActor
			{
				UPROPERTY()
				bool DeclarationWorked = false;

				UPROPERTY()
				bool AssignmentWorked = false;

				UPROPERTY()
				bool GetWorked = false;

				UPROPERTY()
				bool NullCheckWorked = false;

				UPROPERTY()
				bool ComparisonWorked = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Test declaration
					TSubclassOf<AActor> ActorClass;
					DeclarationWorked = true;

					// Test null by default
					if (ActorClass == nullptr)
					{
						NullCheckWorked = true;
					}

					// Test assignment
					ActorClass = AActor::StaticClass();
					if (ActorClass != nullptr)
					{
						AssignmentWorked = true;
					}

					// Test Get() method
					UClass ClassRef = ActorClass.Get();
					if (ClassRef != nullptr)
					{
						GetWorked = true;
					}

					// Test comparison
					TSubclassOf<AActor> SameClass = AActor::StaticClass();
					if (ActorClass == SameClass)
					{
						ComparisonWorked = true;
					}
				}
			}
			)AS"),
			TEXT("ACoverageSubclassOfBasicsActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Subclass-of-basics actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Subclass-of-basics actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("DeclarationWorked"), true, TEXT("TSubclassOf declaration should work"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("AssignmentWorked"), true, TEXT("TSubclassOf assignment should work"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("GetWorked"), true, TEXT("TSubclassOf Get should work"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("NullCheckWorked"), true, TEXT("TSubclassOf null check should work"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ComparisonWorked"), true, TEXT("TSubclassOf comparison should work"))));
	}

	void TSubclassOfAsProperty()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		static const FName ModuleName(TEXT("ASCoverageSubclassOf_Property"));

		UClass* ScriptClass = CompileReferenceFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageSubclassOfProperty.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageSubclassOfPropertyActor : AActor
			{
				UPROPERTY(EditDefaultsOnly)
				TSubclassOf<AActor> ActorClass;

				UPROPERTY(EditAnywhere, BlueprintReadWrite)
				TSubclassOf<APawn> PawnClass;

				UPROPERTY(Category="Classes")
				TSubclassOf<AActor> CategoryClass;

				UPROPERTY()
				bool PropertiesSet = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					ActorClass = AActor::StaticClass();
					PawnClass = APawn::StaticClass();
					CategoryClass = AActor::StaticClass();

					if (ActorClass != nullptr && PawnClass != nullptr && CategoryClass != nullptr)
					{
						PropertiesSet = true;
					}
				}
			}
			)AS"),
			TEXT("ACoverageSubclassOfPropertyActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Subclass-of-property actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		// Check that properties exist with correct types
		const FProperty* ActorClassProp = ScriptClass->FindPropertyByName(FName(TEXT("ActorClass")));
		ASSERT_THAT(IsNotNull(ActorClassProp, TEXT("ActorClass property should exist")));
		if (ActorClassProp == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ActorClassProp->IsA<FClassProperty>(), TEXT("ActorClass should be FClassProperty")));

		const FProperty* PawnClassProp = ScriptClass->FindPropertyByName(FName(TEXT("PawnClass")));
		ASSERT_THAT(IsNotNull(PawnClassProp, TEXT("PawnClass property should exist")));
		if (PawnClassProp == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(PawnClassProp->IsA<FClassProperty>(), TEXT("PawnClass should be FClassProperty")));

		// Check specifiers
		ASSERT_THAT(IsTrue(ActorClassProp->HasAnyPropertyFlags(CPF_Edit), TEXT("EditDefaultsOnly should set CPF_Edit")));
		ASSERT_THAT(IsTrue(ActorClassProp->HasAnyPropertyFlags(CPF_DisableEditOnInstance), TEXT("EditDefaultsOnly should disable instance edit")));
		ASSERT_THAT(IsTrue(PawnClassProp->HasAnyPropertyFlags(CPF_BlueprintVisible), TEXT("BlueprintReadWrite should set CPF_BlueprintVisible")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Subclass-of-property actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("PropertiesSet"), true, TEXT("TSubclassOf properties should be assignable"))));
	}

	void TSubclassOfSpawn()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		static const FName ModuleName(TEXT("ASCoverageSubclassOf_Spawn"));

		UClass* ScriptClass = CompileReferenceFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageSubclassOfSpawn.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageSubclassOfSpawnActor : AActor
			{
				UPROPERTY()
				TSubclassOf<AActor> ActorClassToSpawn;

				UPROPERTY()
				TSubclassOf<APawn> PawnClassToSpawn;

				UPROPERTY()
				bool ActorSpawnWorked = false;

				UPROPERTY()
				bool PawnSpawnWorked = false;

				UPROPERTY()
				AActor SpawnedActorRef;

				UPROPERTY()
				APawn SpawnedPawnRef;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Set class references
					ActorClassToSpawn = AActor::StaticClass();
					PawnClassToSpawn = APawn::StaticClass();

					// Spawn using TSubclassOf
					if (ActorClassToSpawn != nullptr)
					{
						SpawnedActorRef = SpawnActor(ActorClassToSpawn);
						if (SpawnedActorRef != nullptr)
						{
							ActorSpawnWorked = true;
						}
					}

					if (PawnClassToSpawn != nullptr)
					{
						SpawnedPawnRef = Cast<APawn>(SpawnActor(PawnClassToSpawn));
						if (SpawnedPawnRef != nullptr)
						{
							PawnSpawnWorked = true;
						}
					}
				}
			}
			)AS"),
			TEXT("ACoverageSubclassOfSpawnActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Subclass-of-spawn actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Subclass-of-spawn actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ActorSpawnWorked"), true, TEXT("Spawn with TSubclassOf<AActor> should work"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("PawnSpawnWorked"), true, TEXT("Spawn with TSubclassOf<APawn> should work"))));
	}

	void TSubclassOfTypeCheck()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		static const FName ModuleName(TEXT("ASCoverageSubclassOf_TypeCheck"));

		UClass* ScriptClass = CompileReferenceFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageSubclassOfTypeCheck.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageSubclassOfTypeCheckActor : AActor
			{
				UPROPERTY()
				bool IsChildOfActorWorked = false;

				UPROPERTY()
				bool IsChildOfPawnWorked = false;

				UPROPERTY()
				bool PawnIsChildOfActorWorked = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					TSubclassOf<AActor> ActorClass = AActor::StaticClass();
					TSubclassOf<APawn> PawnClass = APawn::StaticClass();

					// Check if AActor is child of AActor (itself)
					UClass ActorClassRef = ActorClass.Get();
					if (ActorClassRef.IsChildOf(AActor::StaticClass()))
					{
						IsChildOfActorWorked = true;
					}

					// Check if APawn is child of APawn (itself)
					UClass PawnClassRef = PawnClass.Get();
					if (PawnClassRef.IsChildOf(APawn::StaticClass()))
					{
						IsChildOfPawnWorked = true;
					}

					// Check if APawn is child of AActor (inheritance)
					if (PawnClassRef.IsChildOf(AActor::StaticClass()))
					{
						PawnIsChildOfActorWorked = true;
					}
				}
			}
			)AS"),
			TEXT("ACoverageSubclassOfTypeCheckActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Subclass-of-typecheck actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Subclass-of-typecheck actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("IsChildOfActorWorked"), true, TEXT("AActor should be child of AActor"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("IsChildOfPawnWorked"), true, TEXT("APawn should be child of APawn"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("PawnIsChildOfActorWorked"), true, TEXT("APawn should be child of AActor"))));
	}

	void WeakObjectPtrNullComparisonAndReassignment()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		static const FName ModuleName(TEXT("ASCoverageWeakRef_NullReassign"));

		UClass* ScriptClass = CompileReferenceFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageWeakRefNullReassign.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageWeakRefNullReassignActor : AActor
			{
				UPROPERTY()
				TWeakObjectPtr<AActor> WeakTarget;

				UPROPERTY()
				bool DefaultEqualsNull = false;

				UPROPERTY()
				bool AssignedNotNull = false;

				UPROPERTY()
				bool ResetEqualsNull = false;

				UPROPERTY()
				bool ReassignedToNewObject = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					DefaultEqualsNull = WeakTarget == nullptr;

					AActor FirstActor = SpawnActor(AActor::StaticClass());
					WeakTarget = FirstActor;
					AssignedNotNull = WeakTarget != nullptr && WeakTarget.Get() == FirstActor;

					WeakTarget = nullptr;
					ResetEqualsNull = WeakTarget == nullptr && WeakTarget.Get() == nullptr;

					AActor SecondActor = SpawnActor(AActor::StaticClass());
					WeakTarget = SecondActor;
					ReassignedToNewObject = WeakTarget.IsValid() && WeakTarget.Get() == SecondActor && WeakTarget.Get() != FirstActor;
				}
			}
			)AS"),
			TEXT("ACoverageWeakRefNullReassignActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Weak-ref null/reassign actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Weak-ref null/reassign actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("DefaultEqualsNull"), true, TEXT("Default TWeakObjectPtr should compare equal to nullptr"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("AssignedNotNull"), true, TEXT("Assigned TWeakObjectPtr should compare not equal to nullptr"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ResetEqualsNull"), true, TEXT("TWeakObjectPtr assigned nullptr should compare equal to nullptr"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ReassignedToNewObject"), true, TEXT("TWeakObjectPtr should reassign to a new object"))));
	}

	void WeakObjectPtrBreaksBackReferenceCycle()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		static const FName ModuleName(TEXT("ASCoverageWeakRef_BreakCycle"));

		UClass* ScriptClass = CompileReferenceFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageWeakRefBreakCycle.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageWeakRefCycleChild : AActor
			{
				UPROPERTY()
				TWeakObjectPtr<AActor> WeakParent;

				UFUNCTION()
				void SetParent(AActor Parent)
				{
					WeakParent = Parent;
				}

				UFUNCTION()
				bool HasWeakParent(AActor ExpectedParent)
				{
					return WeakParent.IsValid() && WeakParent.Get() == ExpectedParent;
				}
			}

			UCLASS()
			class ACoverageWeakRefBreakCycleActor : AActor
			{
				UPROPERTY()
				ACoverageWeakRefCycleChild StrongChild;

				UPROPERTY()
				TWeakObjectPtr<AActor> WeakParent;

				UPROPERTY()
				bool StrongForwardReferenceAlive = false;

				UPROPERTY()
				bool WeakBackReferenceDoesNotOwn = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					StrongChild = Cast<ACoverageWeakRefCycleChild>(SpawnActor(ACoverageWeakRefCycleChild::StaticClass()));
					WeakParent = this;
					StrongChild.SetParent(this);

					TWeakObjectPtr<AActor> WeakChild = StrongChild;
					CoverageGC::ForceGarbageCollectionNow();

					StrongForwardReferenceAlive = WeakChild.IsValid() && IsValid(StrongChild);
					WeakBackReferenceDoesNotOwn = WeakParent.IsValid() && WeakParent.Get() == this && StrongChild.HasWeakParent(this);
				}
			}
			)AS"),
			TEXT("ACoverageWeakRefBreakCycleActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Weak-ref back-reference actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Weak-ref back-reference actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StrongForwardReferenceAlive"), true, TEXT("Strong forward reference should keep child alive"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("WeakBackReferenceDoesNotOwn"), true, TEXT("Weak back-reference should observe parent without owning it"))));
	}

	void WeakObjectPtrArrayContainer()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		static const FName ModuleName(TEXT("ASCoverageWeakRef_ArrayContainer"));

		UClass* ScriptClass = CompileReferenceFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageWeakRefArrayContainer.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageWeakRefArrayContainerActor : AActor
			{
				UPROPERTY()
				TArray<TWeakObjectPtr<AActor>> WeakActors;

				UPROPERTY()
				bool ArrayStoredWeakRefs = false;

				UPROPERTY()
				bool ArrayNullElementWorked = false;

				UPROPERTY()
				bool ArrayInvalidatedDestroyedElement = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					AActor FirstActor = SpawnActor(AActor::StaticClass());
					AActor SecondActor = SpawnActor(AActor::StaticClass());

					TWeakObjectPtr<AActor> WeakFirst = FirstActor;
					TWeakObjectPtr<AActor> WeakSecond = SecondActor;
					TWeakObjectPtr<AActor> EmptyWeak;

					WeakActors.Add(WeakFirst);
					WeakActors.Add(WeakSecond);
					WeakActors.Add(EmptyWeak);

					ArrayStoredWeakRefs = WeakActors.Num() == 3 && WeakActors[0].Get() == FirstActor && WeakActors[1].Get() == SecondActor;
					ArrayNullElementWorked = WeakActors[2] == nullptr;

					SecondActor.DestroyActor();
					ArrayInvalidatedDestroyedElement = !WeakActors[1].IsValid() && WeakActors[1].Get() == nullptr;
				}
			}
			)AS"),
			TEXT("ACoverageWeakRefArrayContainerActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Weak-ref array actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Weak-ref array actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);
		TickWorld(Engine, Spawner.GetWorld(), 0.0f, 2);

		int32 Count = 0;
		ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("WeakActors"), Count), TEXT("TArray<TWeakObjectPtr<AActor>> length should resolve")));
		ASSERT_THAT(AreEqual(3, Count, TEXT("TArray<TWeakObjectPtr<AActor>> should hold three entries")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ArrayStoredWeakRefs"), true, TEXT("TArray<TWeakObjectPtr<AActor>> should store weak references"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ArrayNullElementWorked"), true, TEXT("TArray<TWeakObjectPtr<AActor>> should store null weak references"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ArrayInvalidatedDestroyedElement"), true, TEXT("TArray<TWeakObjectPtr<AActor>> should reflect destroyed element invalidation"))));
	}
};

TEST_CASE("AngelscriptBind.Game.WeakReferenceCoverage.WeakObjectPtrBasics", "[Game][WeakReferenceCoverage]")
{
	FBindFixture_RuntimeWeakReferenceCoverageTests_WeakReferenceCoverage_0 FixtureInstance;
	FixtureInstance.WeakObjectPtrBasics();
}
TEST_CASE("AngelscriptBind.Game.WeakReferenceCoverage.WeakObjectPtrInvalidation", "[Game][WeakReferenceCoverage]")
{
	FBindFixture_RuntimeWeakReferenceCoverageTests_WeakReferenceCoverage_0 FixtureInstance;
	FixtureInstance.WeakObjectPtrInvalidation();
}
TEST_CASE("AngelscriptBind.Game.WeakReferenceCoverage.WeakObjectPtrAsProperty", "[Game][WeakReferenceCoverage]")
{
	FBindFixture_RuntimeWeakReferenceCoverageTests_WeakReferenceCoverage_0 FixtureInstance;
	FixtureInstance.WeakObjectPtrAsProperty();
}
TEST_CASE("AngelscriptBind.Game.WeakReferenceCoverage.TSubclassOfBasics", "[Game][WeakReferenceCoverage]")
{
	FBindFixture_RuntimeWeakReferenceCoverageTests_WeakReferenceCoverage_0 FixtureInstance;
	FixtureInstance.TSubclassOfBasics();
}
TEST_CASE("AngelscriptBind.Game.WeakReferenceCoverage.TSubclassOfAsProperty", "[Game][WeakReferenceCoverage]")
{
	FBindFixture_RuntimeWeakReferenceCoverageTests_WeakReferenceCoverage_0 FixtureInstance;
	FixtureInstance.TSubclassOfAsProperty();
}
TEST_CASE("AngelscriptBind.Game.WeakReferenceCoverage.TSubclassOfSpawn", "[Game][WeakReferenceCoverage]")
{
	FBindFixture_RuntimeWeakReferenceCoverageTests_WeakReferenceCoverage_0 FixtureInstance;
	FixtureInstance.TSubclassOfSpawn();
}
TEST_CASE("AngelscriptBind.Game.WeakReferenceCoverage.TSubclassOfTypeCheck", "[Game][WeakReferenceCoverage]")
{
	FBindFixture_RuntimeWeakReferenceCoverageTests_WeakReferenceCoverage_0 FixtureInstance;
	FixtureInstance.TSubclassOfTypeCheck();
}
TEST_CASE("AngelscriptBind.Game.WeakReferenceCoverage.WeakObjectPtrNullComparisonAndReassignment", "[Game][WeakReferenceCoverage]")
{
	FBindFixture_RuntimeWeakReferenceCoverageTests_WeakReferenceCoverage_0 FixtureInstance;
	FixtureInstance.WeakObjectPtrNullComparisonAndReassignment();
}
TEST_CASE("AngelscriptBind.Game.WeakReferenceCoverage.WeakObjectPtrBreaksBackReferenceCycle", "[Game][WeakReferenceCoverage]")
{
	FBindFixture_RuntimeWeakReferenceCoverageTests_WeakReferenceCoverage_0 FixtureInstance;
	FixtureInstance.WeakObjectPtrBreaksBackReferenceCycle();
}
TEST_CASE("AngelscriptBind.Game.WeakReferenceCoverage.WeakObjectPtrArrayContainer", "[Game][WeakReferenceCoverage]")
{
	FBindFixture_RuntimeWeakReferenceCoverageTests_WeakReferenceCoverage_0 FixtureInstance;
	FixtureInstance.WeakObjectPtrArrayContainer();
}


struct FBindFixture_RuntimeWeakReferenceCoverageTests_SubclassCovariance_1 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using SubclassCovariance = FBindFixture_RuntimeWeakReferenceCoverageTests_SubclassCovariance_1;

    void DerivedClassValueCopiesAndBindsToConstBaseInput()
    {
        FRuntimeLiteralFixture Runtime(*TestRunner);
        FCompileObservation Observation;
        const bool Ready = Runtime.Compile(TEXT("SubclassCovariance"), TEXT("SubclassCovariance.as"), TEXT(R"AS(
            UCLASS() class UClassVarianceProbe : UObject
            {
                UClass ReadBase(const TSubclassOf<AActor>& Type) { return Type.Get(); }
                UFUNCTION() UClass Probe(TSubclassOf<APawn> Input)
                {
                    TSubclassOf<AActor> Copy = Input;
                    if (Copy.Get() != ReadBase(Input)) return nullptr;
                    return Copy.Get();
                }
            }
        )AS"), Observation);
        ASSERT_THAT(IsTrue(Ready)); if (!Ready) return;
        auto* Class = Runtime.CompiledOwner->FindScriptClass(TEXT("UClassVarianceProbe"));
        ASSERT_THAT(IsNotNull(Class)); if (!Class) return;
        TStrongObjectPtr<UObject> Instance(NewObject<UObject>(GetTransientPackage(), Class));
        auto* Function = Instance->FindFunction(TEXT("Probe"));
        ASSERT_THAT(IsNotNull(Function)); if (!Function) return;
        FStructOnScope Params(Function);
        auto* Input = FindFProperty<FClassProperty>(Function, TEXT("Input"));
        auto* Return = CastField<FClassProperty>(Function->GetReturnProperty());
        ASSERT_THAT(IsNotNull(Input)); ASSERT_THAT(IsNotNull(Return)); if (!Input || !Return) return;
        Input->SetObjectPropertyValue_InContainer(Params.GetStructMemory(), APawn::StaticClass());
        Instance->ProcessEvent(Function, Params.GetStructMemory());
        ASSERT_THAT(AreEqual(static_cast<UObject*>(APawn::StaticClass()), Return->GetObjectPropertyValue_InContainer(Params.GetStructMemory())));
    }
    void Reject(const TCHAR* Source, const TCHAR* Name)
    {
        FRuntimeLiteralFixture Runtime(*TestRunner);
        FCompileObservation Observation;
        const bool Ready = Runtime.Compile(TEXT("SubclassCovarianceBoundary"), TEXT("SubclassCovarianceBoundary.as"), Source, Observation);
        ASSERT_THAT(IsFalse(Ready));
        ASSERT_THAT(IsNotNull(Runtime.CompiledOwner)); if (!Runtime.CompiledOwner) return;
        ASSERT_THAT(IsTrue(Runtime.CompiledOwner->GetDiagnostic().Contains(Name)));
        ASSERT_THAT(IsNull(Runtime.CompiledOwner->FindScriptClass(TEXT("UClassVarianceProbe"))));
    }
    void BaseValueDoesNotImplicitlyNarrowToDerivedClassConstraint()
    {
        Reject(TEXT(R"AS(
            UCLASS() class UClassVarianceProbe : UObject
            {
                void ReadPawn(TSubclassOf<APawn> Type) {}
                UFUNCTION() void Probe(TSubclassOf<AActor> Input) { ReadPawn(Input); }
            }
        )AS"), TEXT("ReadPawn"));
    }
    void MutableBaseOutputDoesNotAliasDerivedConstraintStorage()
    {
        Reject(TEXT(R"AS(
            UCLASS() class UClassVarianceProbe : UObject
            {
                void Replace(TSubclassOf<AActor>& Type) { Type = AActor::StaticClass(); }
                UFUNCTION() void Probe(TSubclassOf<APawn> Input) { Replace(Input); }
            }
        )AS"), TEXT("Replace"));
    }
};

TEST_CASE("AngelscriptBind.Game.SubclassCovariance.DerivedClassValueCopiesAndBindsToConstBaseInput", "[Game][SubclassCovariance]")
{
	FBindFixture_RuntimeWeakReferenceCoverageTests_SubclassCovariance_1 FixtureInstance;
	FixtureInstance.DerivedClassValueCopiesAndBindsToConstBaseInput();
}
TEST_CASE("AngelscriptBind.Game.SubclassCovariance.BaseValueDoesNotImplicitlyNarrowToDerivedClassConstraint", "[Game][SubclassCovariance]")
{
	FBindFixture_RuntimeWeakReferenceCoverageTests_SubclassCovariance_1 FixtureInstance;
	FixtureInstance.BaseValueDoesNotImplicitlyNarrowToDerivedClassConstraint();
}
TEST_CASE("AngelscriptBind.Game.SubclassCovariance.MutableBaseOutputDoesNotAliasDerivedConstraintStorage", "[Game][SubclassCovariance]")
{
	FBindFixture_RuntimeWeakReferenceCoverageTests_SubclassCovariance_1 FixtureInstance;
	FixtureInstance.MutableBaseOutputDoesNotAliasDerivedConstraintStorage();
}


#endif
