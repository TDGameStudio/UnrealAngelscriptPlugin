#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/StructOnScope.h"
#include "Misc/ScopeExit.h"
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

struct FBindFixture_RuntimeGcCoverageTests_GcCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using GcCoverage = FBindFixture_RuntimeGcCoverageTests_GcCoverage_0;

    static UClass* CompileGcFixture(FAutomationTestBase& Test, FRuntimeLiteralFixture& Runtime,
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

	void GCBasicReclaim()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		static const FName ModuleName(TEXT("ASCoverageGC_BasicReclaim"));

		UClass* ScriptClass = CompileGcFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageGCBasicReclaim.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageGCBasicReclaimActor : AActor
			{
				UPROPERTY()
				bool WeakRefInvalidatedAfterGC = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Create a local object that has no strong references
					UObject TempObject = NewObject(GetTransientPackage(), UTexture2D::StaticClass());

					// Create weak reference to track it
					TWeakObjectPtr<UObject> WeakRef = TempObject;

					// At this point, only the local variable holds it
					// Local variables do not protect from GC in AngelScript

					// Clear the local reference
					TempObject = nullptr;

					// Force garbage collection
					CoverageGC::ForceGarbageCollectionNow();

					// After GC, the weak reference should be invalid
					if (!WeakRef.IsValid())
					{
						WeakRefInvalidatedAfterGC = true;
					}
				}
			}
			)AS"),
			TEXT("ACoverageGCBasicReclaimActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("GC-basic-reclaim actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("GC-basic-reclaim actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("WeakRefInvalidatedAfterGC"), true,
			TEXT("Unreferenced object should be collected and weak reference invalidated"))));
	}

	void GCUPropertyProtection()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		static const FName ModuleName(TEXT("ASCoverageGC_UPropertyProtection"));

		UClass* ScriptClass = CompileGcFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageGCUPropertyProtection.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageGCUPropertyProtectionActor : AActor
			{
				UPROPERTY()
				UObject StrongRefObject;

				UPROPERTY()
				bool ObjectSurvivedGC = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Create an object and hold it in UPROPERTY member
					StrongRefObject = NewObject(GetTransientPackage(), UTexture2D::StaticClass());

					// Create weak reference to verify it survives
					TWeakObjectPtr<UObject> WeakRef = StrongRefObject;

					// Force garbage collection
					CoverageGC::ForceGarbageCollectionNow();

					// UPROPERTY should protect the object from GC
					if (WeakRef.IsValid() && IsValid(StrongRefObject))
					{
						ObjectSurvivedGC = true;
					}
				}
			}
			)AS"),
			TEXT("ACoverageGCUPropertyProtectionActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("GC-UPROPERTY-protection actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("GC-UPROPERTY-protection actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ObjectSurvivedGC"), true,
			TEXT("UPROPERTY member should protect object from GC"))));
	}

	void GCWeakPtrInvalidation()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		static const FName ModuleName(TEXT("ASCoverageGC_WeakPtrInvalidation"));

		UClass* ScriptClass = CompileGcFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageGCWeakPtrInvalidation.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageGCWeakPtrInvalidationActor : AActor
			{
				UPROPERTY()
				bool WeakPtrValidBeforeGC = false;

				UPROPERTY()
				bool WeakPtrInvalidAfterGC = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Create an object with no strong references
					UObject TempObject = NewObject(GetTransientPackage(), UTexture2D::StaticClass());

					// Create weak reference
					TWeakObjectPtr<UObject> WeakRef = TempObject;

					// Verify weak ref is initially valid
					if (WeakRef.IsValid())
					{
						WeakPtrValidBeforeGC = true;
					}

					// Clear strong reference
					TempObject = nullptr;

					// Force GC
					CoverageGC::ForceGarbageCollectionNow();

					// Weak reference should now be invalid
					if (!WeakRef.IsValid())
					{
						WeakPtrInvalidAfterGC = true;
					}
				}
			}
			)AS"),
			TEXT("ACoverageGCWeakPtrInvalidationActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("GC-weak-ptr-invalidation actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("GC-weak-ptr-invalidation actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("WeakPtrValidBeforeGC"), true,
			TEXT("TWeakObjectPtr should be valid before GC"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("WeakPtrInvalidAfterGC"), true,
			TEXT("TWeakObjectPtr should become invalid after GC collects the object"))));
	}

	void GCContainerProtection()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		static const FName ModuleName(TEXT("ASCoverageGC_ContainerProtection"));

		UClass* ScriptClass = CompileGcFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageGCContainerProtection.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageGCContainerProtectionActor : AActor
			{
				UPROPERTY()
				TArray<UObject> ObjectArray;

				UPROPERTY()
				TMap<int32, UObject> ObjectMap;

				UPROPERTY()
				bool ArrayObjectSurvivedGC = false;

				UPROPERTY()
				bool MapObjectSurvivedGC = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Create objects and store in containers
					UObject ArrayObject = NewObject(GetTransientPackage(), UTexture2D::StaticClass());
					ObjectArray.Add(ArrayObject);

					UObject MapObject = NewObject(GetTransientPackage(), UTexture2D::StaticClass());
					ObjectMap.Add(1, MapObject);

					// Create weak references to verify survival
					TWeakObjectPtr<UObject> WeakArrayRef = ArrayObject;
					TWeakObjectPtr<UObject> WeakMapRef = MapObject;

					// Clear local references
					ArrayObject = nullptr;
					MapObject = nullptr;

					// Force GC
					CoverageGC::ForceGarbageCollectionNow();

					// Container members should protect objects from GC
					if (WeakArrayRef.IsValid() && IsValid(ObjectArray[0]))
					{
						ArrayObjectSurvivedGC = true;
					}

					UObject RetrievedMapObject = ObjectMap[1];
					if (WeakMapRef.IsValid() && IsValid(RetrievedMapObject))
					{
						MapObjectSurvivedGC = true;
					}
				}
			}
			)AS"),
			TEXT("ACoverageGCContainerProtectionActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("GC-container-protection actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("GC-container-protection actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ArrayObjectSurvivedGC"), true,
			TEXT("TArray<UObject> should protect contained objects from GC"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("MapObjectSurvivedGC"), true,
			TEXT("TMap with UObject values should protect contained objects from GC"))));
	}

	void GCCrossFrameHold()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		static const FName ModuleName(TEXT("ASCoverageGC_CrossFrameHold"));

		UClass* ScriptClass = CompileGcFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageGCCrossFrameHold.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageGCCrossFrameHoldActor : AActor
			{
				UPROPERTY()
				UObject HeldObject;

				UPROPERTY()
				TWeakObjectPtr<UObject> WeakRef;

				UPROPERTY()
				int32 FrameCount = 0;

				UPROPERTY()
				bool ObjectValidAfterMultipleFrames = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Create object and hold it
					HeldObject = NewObject(GetTransientPackage(), UTexture2D::StaticClass());
					WeakRef = HeldObject;
				}

				UFUNCTION(BlueprintOverride)
				void Tick(float DeltaSeconds)
				{
					FrameCount++;

					// After 3 frames, force GC and verify object still exists
					if (FrameCount == 3)
					{
						CoverageGC::ForceGarbageCollectionNow();

						if (WeakRef.IsValid() && IsValid(HeldObject))
						{
							ObjectValidAfterMultipleFrames = true;
						}
					}
				}
			}
			)AS"),
			TEXT("ACoverageGCCrossFrameHoldActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("GC-cross-frame-hold actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS);
		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("GC-cross-frame-hold actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		// Tick multiple frames
		for (int32 i = 0; i < 5; ++i)
		{
			TickWorld(Engine, Spawner.GetWorld(), 0.016f, 1);
		}

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ObjectValidAfterMultipleFrames"), true,
			TEXT("Objects held in UPROPERTY should survive GC across multiple frames"))));
	}

	void GCLocalVariableNoProtection()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		static const FName ModuleName(TEXT("ASCoverageGC_LocalVariableNoProtection"));

		UClass* ScriptClass = CompileGcFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageGCLocalVariableNoProtection.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageGCLocalVariableNoProtectionActor : AActor
			{
				UPROPERTY()
				bool LocalVariableDidNotProtect = false;

				void TestLocalScope()
				{
					// Create object in local scope
					UObject LocalObject = NewObject(GetTransientPackage(), UTexture2D::StaticClass());

					// Create weak reference to track it
					TWeakObjectPtr<UObject> WeakRef = LocalObject;

					// Force GC while local variable still exists
					CoverageGC::ForceGarbageCollectionNow();

					// Local variables in AngelScript do NOT protect from GC
					// (Unlike C++ stack variables which do protect)
					if (!WeakRef.IsValid())
					{
						LocalVariableDidNotProtect = true;
					}
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					TestLocalScope();
				}
			}
			)AS"),
			TEXT("ACoverageGCLocalVariableNoProtectionActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("GC-local-variable-no-protection actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("GC-local-variable-no-protection actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("LocalVariableDidNotProtect"), true,
			TEXT("Local variables should NOT protect objects from GC in AngelScript"))));
	}

	void GCCollectionMethods()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		static const FName ModuleName(TEXT("ASCoverageGC_CollectionMethods"));

		UClass* ScriptClass = CompileGcFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageGCCollectionMethods.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageGCCollectionMethodsActor : AActor
			{
				UPROPERTY()
				bool CollectGarbageWorked = false;

				UPROPERTY()
				bool ForceGarbageCollectionWorked = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Test CollectGarbage()
					{
						UObject TempObject = NewObject(GetTransientPackage(), UTexture2D::StaticClass());
						TWeakObjectPtr<UObject> WeakRef = TempObject;
						TempObject = nullptr;

						CoverageGC::CollectGarbageNow();

						if (!WeakRef.IsValid())
						{
							CollectGarbageWorked = true;
						}
					}

					// Test ForceGarbageCollection()
					{
						UObject TempObject2 = NewObject(GetTransientPackage(), UTexture2D::StaticClass());
						TWeakObjectPtr<UObject> WeakRef2 = TempObject2;
						TempObject2 = nullptr;

						CoverageGC::ForceGarbageCollectionNow();

						if (!WeakRef2.IsValid())
						{
							ForceGarbageCollectionWorked = true;
						}
					}
				}
			}
			)AS"),
			TEXT("ACoverageGCCollectionMethodsActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("GC-collection-methods actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("GC-collection-methods actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("CollectGarbageWorked"), true,
			TEXT("CoverageGC::CollectGarbageNow() should trigger garbage collection"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ForceGarbageCollectionWorked"), true,
			TEXT("CoverageGC::ForceGarbageCollectionNow() should trigger garbage collection"))));
	}

	void GCIsValidCheck()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		static const FName ModuleName(TEXT("ASCoverageGC_IsValidCheck"));

		UClass* ScriptClass = CompileGcFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageGCIsValidCheck.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageGCIsValidCheckActor : AActor
			{
				UPROPERTY()
				bool IsValidReturnedTrueBeforeGC = false;

				UPROPERTY()
				bool IsValidDetectedInvalidObject = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Create object
					UObject TempObject = NewObject(GetTransientPackage(), UTexture2D::StaticClass());

					// IsValid should return true for live object
					if (IsValid(TempObject))
					{
						IsValidReturnedTrueBeforeGC = true;
					}

					// Get weak reference, then clear strong ref
					TWeakObjectPtr<UObject> WeakRef = TempObject;
					TempObject = nullptr;

					// Force GC
					CoverageGC::ForceGarbageCollectionNow();

					// Try to get object from weak ref
					UObject RetrievedObject = WeakRef.Get();

					// IsValid should return false (or RetrievedObject is nullptr)
					if (RetrievedObject == nullptr || !IsValid(RetrievedObject))
					{
						IsValidDetectedInvalidObject = true;
					}
				}
			}
			)AS"),
			TEXT("ACoverageGCIsValidCheckActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("GC-IsValid-check actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("GC-IsValid-check actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("IsValidReturnedTrueBeforeGC"), true,
			TEXT("IsValid() should return true for live objects"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("IsValidDetectedInvalidObject"), true,
			TEXT("IsValid() should detect invalid/collected objects"))));
	}

	void GCNewObjectOuterAndCollection()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		static const FName ModuleName(TEXT("ASCoverageGC_NewObjectOuter"));

		UClass* ScriptClass = CompileGcFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageGCNewObjectOuter.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageGCNewObjectOuterActor : AActor
			{
				UPROPERTY()
				bool NewObjectCreatedWithOuter = false;

				UPROPERTY()
				bool UnreferencedNewObjectCollected = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					UObject CreatedObject = NewObject(GetTransientPackage(), UTexture2D::StaticClass(), FName("CoverageGCNewObjectOuter"));
					TWeakObjectPtr<UObject> WeakCreatedObject = CreatedObject;

					NewObjectCreatedWithOuter = CreatedObject != nullptr &&
						CreatedObject.GetOuter() == GetTransientPackage() &&
						CreatedObject.IsA(UTexture2D::StaticClass());

					CreatedObject = nullptr;
					CoverageGC::ForceGarbageCollectionNow();

					UnreferencedNewObjectCollected = !WeakCreatedObject.IsValid() && WeakCreatedObject.Get() == nullptr;
				}
			}
			)AS"),
			TEXT("ACoverageGCNewObjectOuterActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("GC-NewObject-outer actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("GC-NewObject-outer actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("NewObjectCreatedWithOuter"), true,
			TEXT("NewObject should create an object with the supplied Outer"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("UnreferencedNewObjectCollected"), true,
			TEXT("Unreferenced NewObject result should be collectible"))));
	}

	void GCRootReachability()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		static const FName ModuleName(TEXT("ASCoverageGC_RootReachability"));

		UClass* ScriptClass = CompileGcFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageGCRootReachability.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageGCRootReachabilityActor : AActor
			{
				UPROPERTY()
				bool RootedObjectSurvivedGC = false;

				UPROPERTY()
				bool RemovedRootAllowedCollection = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					UObject RootedObject = NewObject(GetTransientPackage(), UTexture2D::StaticClass(), FName("CoverageGCRootedObject"));
					RootedObject.AddToRoot();

					TWeakObjectPtr<UObject> WeakRootedObject = RootedObject;
					RootedObject = nullptr;

					CoverageGC::ForceGarbageCollectionNow();
					RootedObjectSurvivedGC = WeakRootedObject.IsValid();

					UObject UnrootedObject = WeakRootedObject.Get();
					if (UnrootedObject != nullptr)
					{
						UnrootedObject.RemoveFromRoot();
					}
					UnrootedObject = nullptr;

					CoverageGC::ForceGarbageCollectionNow();
					RemovedRootAllowedCollection = !WeakRootedObject.IsValid() && WeakRootedObject.Get() == nullptr;
				}
			}
			)AS"),
			TEXT("ACoverageGCRootReachabilityActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("GC-root-reachability actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("GC-root-reachability actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("RootedObjectSurvivedGC"), true,
			TEXT("Rooted object should remain reachable during GC"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("RemovedRootAllowedCollection"), true,
			TEXT("Removing root protection should allow later collection"))));
	}

	void GCUPropertyReachabilityChain()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		static const FName ModuleName(TEXT("ASCoverageGC_UPropertyReachabilityChain"));

		UClass* ScriptClass = CompileGcFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageGCUPropertyReachabilityChain.as"),
			TEXT(R"AS(
			UCLASS()
			class UCoverageGCReachabilityNode : UObject
			{
				UPROPERTY()
				UObject Child;
			}

			UCLASS()
			class ACoverageGCReachabilityChainActor : AActor
			{
				UPROPERTY()
				UCoverageGCReachabilityNode RootNode;

				UPROPERTY()
				bool ReachabilityChainSurvivedGC = false;

				UPROPERTY()
				bool ReleasedChainWasCollected = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					RootNode = Cast<UCoverageGCReachabilityNode>(
						NewObject(this, UCoverageGCReachabilityNode::StaticClass(), FName("CoverageGCReachabilityRoot")));

					UObject LeafObject = NewObject(RootNode, UTexture2D::StaticClass(), FName("CoverageGCReachabilityLeaf"));
					RootNode.Child = LeafObject;

					TWeakObjectPtr<UObject> WeakRoot = RootNode;
					TWeakObjectPtr<UObject> WeakLeaf = LeafObject;
					LeafObject = nullptr;

					CoverageGC::ForceGarbageCollectionNow();
					ReachabilityChainSurvivedGC = WeakRoot.IsValid() && WeakLeaf.IsValid() && RootNode.Child != nullptr;

					RootNode.Child = nullptr;
					RootNode = nullptr;

					CoverageGC::ForceGarbageCollectionNow();
					ReleasedChainWasCollected = !WeakRoot.IsValid() && !WeakLeaf.IsValid();
				}
			}
			)AS"),
			TEXT("ACoverageGCReachabilityChainActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("GC-UPROPERTY-reachability-chain actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("GC-UPROPERTY-reachability-chain actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ReachabilityChainSurvivedGC"), true,
			TEXT("UPROPERTY reachability should traverse nested object references"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ReleasedChainWasCollected"), true,
			TEXT("Released UPROPERTY chain should become collectible"))));
	}

	void GCStrongCycleReclaim()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		static const FName ModuleName(TEXT("ASCoverageGC_StrongCycleReclaim"));

		UClass* ScriptClass = CompileGcFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageGCStrongCycleReclaim.as"),
			TEXT(R"AS(
			UCLASS()
			class UCoverageGCCycleNode : UObject
			{
				UPROPERTY()
				UObject Other;
			}

			UCLASS()
			class ACoverageGCStrongCycleActor : AActor
			{
				UPROPERTY()
				bool StrongCycleCreated = false;

				UPROPERTY()
				bool StrongCycleCollected = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					UCoverageGCCycleNode NodeA = Cast<UCoverageGCCycleNode>(
						NewObject(GetTransientPackage(), UCoverageGCCycleNode::StaticClass(), FName("CoverageGCCycleA")));
					UCoverageGCCycleNode NodeB = Cast<UCoverageGCCycleNode>(
						NewObject(GetTransientPackage(), UCoverageGCCycleNode::StaticClass(), FName("CoverageGCCycleB")));

					NodeA.Other = NodeB;
					NodeB.Other = NodeA;

					TWeakObjectPtr<UObject> WeakA = NodeA;
					TWeakObjectPtr<UObject> WeakB = NodeB;
					StrongCycleCreated = WeakA.IsValid() && WeakB.IsValid();

					NodeA = nullptr;
					NodeB = nullptr;

					CoverageGC::ForceGarbageCollectionNow();
					StrongCycleCollected = !WeakA.IsValid() && !WeakB.IsValid();
				}
			}
			)AS"),
			TEXT("ACoverageGCStrongCycleActor"));
		auto* CompiledEngine = Runtime.CompiledOwner ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine()) : nullptr;
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("GC-strong-cycle actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("GC-strong-cycle actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StrongCycleCreated"), true,
			TEXT("Strong reference cycle should be created before GC"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("StrongCycleCollected"), true,
			TEXT("Unreachable strong reference cycle should be collected by mark-sweep GC"))));
	}
};

TEST_CASE("AngelscriptBind.Game.GcCoverage.GCBasicReclaim", "[Game][GcCoverage]")
{
	FBindFixture_RuntimeGcCoverageTests_GcCoverage_0 FixtureInstance;
	FixtureInstance.GCBasicReclaim();
}
TEST_CASE("AngelscriptBind.Game.GcCoverage.GCUPropertyProtection", "[Game][GcCoverage]")
{
	FBindFixture_RuntimeGcCoverageTests_GcCoverage_0 FixtureInstance;
	FixtureInstance.GCUPropertyProtection();
}
TEST_CASE("AngelscriptBind.Game.GcCoverage.GCWeakPtrInvalidation", "[Game][GcCoverage]")
{
	FBindFixture_RuntimeGcCoverageTests_GcCoverage_0 FixtureInstance;
	FixtureInstance.GCWeakPtrInvalidation();
}
TEST_CASE("AngelscriptBind.Game.GcCoverage.GCContainerProtection", "[Game][GcCoverage]")
{
	FBindFixture_RuntimeGcCoverageTests_GcCoverage_0 FixtureInstance;
	FixtureInstance.GCContainerProtection();
}
TEST_CASE("AngelscriptBind.Game.GcCoverage.GCCrossFrameHold", "[Game][GcCoverage]")
{
	FBindFixture_RuntimeGcCoverageTests_GcCoverage_0 FixtureInstance;
	FixtureInstance.GCCrossFrameHold();
}
TEST_CASE("AngelscriptBind.Game.GcCoverage.GCLocalVariableNoProtection", "[Game][GcCoverage]")
{
	FBindFixture_RuntimeGcCoverageTests_GcCoverage_0 FixtureInstance;
	FixtureInstance.GCLocalVariableNoProtection();
}
TEST_CASE("AngelscriptBind.Game.GcCoverage.GCCollectionMethods", "[Game][GcCoverage]")
{
	FBindFixture_RuntimeGcCoverageTests_GcCoverage_0 FixtureInstance;
	FixtureInstance.GCCollectionMethods();
}
TEST_CASE("AngelscriptBind.Game.GcCoverage.GCIsValidCheck", "[Game][GcCoverage]")
{
	FBindFixture_RuntimeGcCoverageTests_GcCoverage_0 FixtureInstance;
	FixtureInstance.GCIsValidCheck();
}
TEST_CASE("AngelscriptBind.Game.GcCoverage.GCNewObjectOuterAndCollection", "[Game][GcCoverage]")
{
	FBindFixture_RuntimeGcCoverageTests_GcCoverage_0 FixtureInstance;
	FixtureInstance.GCNewObjectOuterAndCollection();
}
TEST_CASE("AngelscriptBind.Game.GcCoverage.GCRootReachability", "[Game][GcCoverage]")
{
	FBindFixture_RuntimeGcCoverageTests_GcCoverage_0 FixtureInstance;
	FixtureInstance.GCRootReachability();
}
TEST_CASE("AngelscriptBind.Game.GcCoverage.GCUPropertyReachabilityChain", "[Game][GcCoverage]")
{
	FBindFixture_RuntimeGcCoverageTests_GcCoverage_0 FixtureInstance;
	FixtureInstance.GCUPropertyReachabilityChain();
}
TEST_CASE("AngelscriptBind.Game.GcCoverage.GCStrongCycleReclaim", "[Game][GcCoverage]")
{
	FBindFixture_RuntimeGcCoverageTests_GcCoverage_0 FixtureInstance;
	FixtureInstance.GCStrongCycleReclaim();
}


struct FBindFixture_RuntimeGcCoverageTests_NativeRootFlags_1 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using NativeRootFlags = FBindFixture_RuntimeGcCoverageTests_NativeRootFlags_1;

    void ScriptRootingMutatesTheRealNativeObjectFlags()
    {
        FRuntimeLiteralFixture Runtime(*TestRunner);
        FCompileObservation Observation;
        const bool Ready = Runtime.Compile(TEXT("NativeRootFlags"), TEXT("NativeRootFlags.as"), TEXT(R"AS(
            UCLASS() class URootFlagProbe : UObject
            {
                UFUNCTION() void Root(UObject Input) { Input.AddToRoot(); }
                UFUNCTION() void Unroot(UObject Input) { Input.RemoveFromRoot(); }
            }
        )AS"), Observation);
        ASSERT_THAT(IsTrue(Ready)); if (!Ready) return;
        auto* Class = Runtime.CompiledOwner->FindScriptClass(TEXT("URootFlagProbe"));
        ASSERT_THAT(IsNotNull(Class)); if (!Class) return;
        TStrongObjectPtr<UObject> Probe(NewObject<UObject>(GetTransientPackage(), Class));
        TStrongObjectPtr<UTexture2D> Value(NewObject<UTexture2D>());
        ON_SCOPE_EXIT { if (Value->IsRooted()) Value->RemoveFromRoot(); };
        ASSERT_THAT(IsFalse(Value->IsRooted()));
        for (const TCHAR* Name : {TEXT("Root"), TEXT("Unroot")})
        {
            UFunction* Function = Probe->FindFunction(Name);
            ASSERT_THAT(IsNotNull(Function)); if (!Function) return;
            FStructOnScope Parameters(Function);
            auto* Input = FindFProperty<FObjectPropertyBase>(Function, TEXT("Input"));
            ASSERT_THAT(IsNotNull(Input)); if (!Input) return;
            Input->SetObjectPropertyValue_InContainer(Parameters.GetStructMemory(), Value.Get());
            Probe->ProcessEvent(Function, Parameters.GetStructMemory());
            ASSERT_THAT(AreEqual(FCString::Strcmp(Name, TEXT("Root")) == 0, Value->IsRooted()));
        }
    }
};

TEST_CASE("AngelscriptBind.Game.NativeRootFlags.ScriptRootingMutatesTheRealNativeObjectFlags", "[Game][NativeRootFlags]")
{
	FBindFixture_RuntimeGcCoverageTests_NativeRootFlags_1 FixtureInstance;
	FixtureInstance.ScriptRootingMutatesTheRealNativeObjectFlags();
}


#endif
