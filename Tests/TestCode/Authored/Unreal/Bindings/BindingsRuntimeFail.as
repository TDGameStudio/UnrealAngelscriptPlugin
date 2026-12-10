/**
 * @summary Migrated unique Bindings expected-failure scenarios (65 cases).
 * @topic Unreal, Bindings, GameTest, RuntimeFail, Deferred
 */

/**
 * @begin a-actor-mutation-and-lifecycle-01-expected-failure
 * @summary Observe scale/tick/input/replication mutations and every SpawnActor / SpawnPersistentActor / UWorld.SpawnActor overload, including null Class. (expected failure path).
 */
// Runner owns mutation fixtures. Spawn APIs are the behavior under test:
// each SpawnActor/SpawnPersistentActor is destroyed in this file.
// AS-facing API: void Actor.SetActorScale3D(FVector NewScale3D);
// void Actor.SetActorTickInterval(float32 TickInterval);
// void Actor.EnableInput(APlayerController PlayerController);
// void Actor.DisableInput(APlayerController PlayerController);
// void Actor.SetReplicates(bool bInReplicates);
// AActor Actor::SpawnActor overloads; AActor Actor::SpawnPersistentActor overloads;
// AActor UWorld.SpawnActor overload.
// Inputs: Runner-owned AActor and APlayerController for mutations. Spawn uses
// scale (2,3,4), tick interval 0.25, Identity transform, default parameters,
// NAME_None, bDeferredSpawn true/false, and a null TSubclassOf<AActor>.
// Expected observations: Scale becomes (2,3,4). Tick interval becomes 0.25
// then 0. EnableInput creates an input component; DisableInput is issued
// after. SetReplicates(true) then false is visible on GetIsReplicated. Spawn
// helpers return a live actor; null Class is the diagnostic path.
// Boundary/ownership: SetupOwner=Runner for mutations. Spawn cleanup is
// Source via DestroyActor. FixtureIsolated. Null Class is DiagnosticOnly.

namespace TS_AActor_MutationAndLifecycle_01
{
	bool Observe_SetActorScale3D_Nominal(AActor Actor)
	{
		if (Actor is null)
		{
			throw("TS_AActor_MutationAndLifecycle_01 setup: required Actor is null");
		}
		FVector Before = Actor.GetActorScale3D();
		Actor.SetActorScale3D(FVector(2.0, 3.0, 4.0));
		FVector After = Actor.GetActorScale3D();
		Actor.SetActorScale3D(Before);
		return After.Equals(FVector(2.0, 3.0, 4.0));
	}

	bool Observe_SetActorTickInterval_Nominal(AActor Actor)
	{
		if (Actor is null)
		{
			throw("TS_AActor_MutationAndLifecycle_01 setup: required Actor is null");
		}
		float32 Before = Actor.GetActorTickInterval();
		Actor.SetActorTickInterval(0.25);
		float32 After = Actor.GetActorTickInterval();
		Actor.SetActorTickInterval(0.0);
		float32 Restored = Actor.GetActorTickInterval();
		Actor.SetActorTickInterval(Before);
		return After == 0.25 && Restored == 0.0;
	}

	bool Observe_EnableInput_Nominal(AActor Actor, APlayerController Controller)
	{
		if (Actor is null)
		{
			throw("TS_AActor_MutationAndLifecycle_01 setup: required Actor is null");
		}
		if (Controller is null)
		{
			throw("TS_AActor_MutationAndLifecycle_01 setup: required Controller is null");
		}
		Actor.EnableInput(Controller);
		UInputComponent After = Actor.GetInputComponent();
		Actor.DisableInput(Controller);
		return After != nullptr;
	}

	bool Observe_DisableInput_Nominal(AActor Actor, APlayerController Controller)
	{
		if (Actor is null)
		{
			throw("TS_AActor_MutationAndLifecycle_01 setup: required Actor is null");
		}
		if (Controller is null)
		{
			throw("TS_AActor_MutationAndLifecycle_01 setup: required Controller is null");
		}
		Actor.EnableInput(Controller);
		UInputComponent Before = Actor.GetInputComponent();
		Actor.DisableInput(Controller);
		UInputComponent After = Actor.GetInputComponent();
		return Before != nullptr && After == Before;
	}

	bool Observe_SetReplicates_Nominal(AActor Actor)
	{
		if (Actor is null)
		{
			throw("TS_AActor_MutationAndLifecycle_01 setup: required Actor is null");
		}
		Actor.SetReplicates(true);
		bool bEnabled = Actor.GetIsReplicated();
		Actor.SetReplicates(false);
		bool bDisabled = Actor.GetIsReplicated();
		return bEnabled && !bDisabled;
	}

	bool Observe_SpawnActor_Nominal()
	{
		TSubclassOf<AActor> ActorClass = AActor::StaticClass();
		FTransform SpawnTransform(FRotator::ZeroRotator, FVector(100.0, 0.0, 0.0), FVector::OneVector);
		FActorSpawnParameters Params;
		Params.Name = n"TS_AActor_SpawnWithParams";
		Params.NameMode = ESpawnActorNameMode::Requested;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AActor FromParams = AActor::SpawnActor(ActorClass, SpawnTransform, Params);
		if (FromParams is null)
		{
			throw("TS_AActor_MutationAndLifecycle_01 setup: spawn with params returned null");
		}
		bool bParamsLocation = FromParams.GetActorLocation().Equals(FVector(100.0, 0.0, 0.0));
		FromParams.DestroyActor();

		AActor FromLocation = AActor::SpawnActor(ActorClass, FVector(200.0, 0.0, 0.0), FRotator::ZeroRotator, n"TS_AActor_SpawnLocation");
		if (FromLocation is null)
		{
			throw("TS_AActor_MutationAndLifecycle_01 setup: spawn at location returned null");
		}
		bool bLocation = FromLocation.GetActorLocation().Equals(FVector(200.0, 0.0, 0.0));
		UWorld World = FromLocation.GetWorld();
		FromLocation.DestroyActor();

		AActor FromDefaults = AActor::SpawnActor(ActorClass);
		if (FromDefaults is null)
		{
			throw("TS_AActor_MutationAndLifecycle_01 setup: default spawn returned null");
		}
		FromDefaults.DestroyActor();

		ULevel Level;
		AActor FromLevel = AActor::SpawnActor(ActorClass, FVector::ZeroVector, FRotator::ZeroRotator, NAME_None, false, Level);
		if (FromLevel is null)
		{
			throw("TS_AActor_MutationAndLifecycle_01 setup: spawn with level returned null");
		}
		FromLevel.DestroyActor();

		AActor Deferred = AActor::SpawnActor(ActorClass, FVector(300.0, 0.0, 0.0), FRotator::ZeroRotator, n"TS_AActor_SpawnDeferred", true);
		if (Deferred is null)
		{
			throw("TS_AActor_MutationAndLifecycle_01 setup: deferred spawn returned null");
		}
		AActor::FinishSpawningActor(Deferred);
		bool bDeferredLocation = Deferred.GetActorLocation().Equals(FVector(300.0, 0.0, 0.0));
		Deferred.DestroyActor();

		if (World is null)
		{
			throw("TS_AActor_MutationAndLifecycle_01 setup: required World is null");
		}
		FActorSpawnParameters WorldParams;
		WorldParams.Name = n"TS_AActor_WorldSpawn";
		WorldParams.NameMode = ESpawnActorNameMode::Requested;
		WorldParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AActor FromWorld = World.SpawnActor(ActorClass, SpawnTransform, WorldParams);
		if (FromWorld is null)
		{
			throw("TS_AActor_MutationAndLifecycle_01 setup: world spawn returned null");
		}
		FromWorld.DestroyActor();
		return bParamsLocation && bLocation && bDeferredLocation;
	}

	bool Observe_SpawnPersistentActor_Nominal()
	{
		TSubclassOf<AActor> ActorClass = AActor::StaticClass();
		FTransform SpawnTransform(FRotator::ZeroRotator, FVector(400.0, 0.0, 0.0), FVector::OneVector);
		FActorSpawnParameters Params;
		Params.Name = n"TS_AActor_PersistentParams";
		Params.NameMode = ESpawnActorNameMode::Requested;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AActor FromParams = AActor::SpawnPersistentActor(ActorClass, SpawnTransform, Params);
		if (FromParams is null)
		{
			throw("TS_AActor_MutationAndLifecycle_01 setup: persistent spawn with params returned null");
		}
		bool bParamsLocation = FromParams.GetActorLocation().Equals(FVector(400.0, 0.0, 0.0));
		FromParams.DestroyActor();

		AActor FromLocation = AActor::SpawnPersistentActor(ActorClass, FVector(450.0, 0.0, 0.0), FRotator::ZeroRotator, n"TS_AActor_PersistentLocation");
		if (FromLocation is null)
		{
			throw("TS_AActor_MutationAndLifecycle_01 setup: persistent spawn at location returned null");
		}
		bool bLocation = FromLocation.GetActorLocation().Equals(FVector(450.0, 0.0, 0.0));
		FromLocation.DestroyActor();

		AActor FromDefaults = AActor::SpawnPersistentActor(ActorClass);
		if (FromDefaults is null)
		{
			throw("TS_AActor_MutationAndLifecycle_01 setup: default persistent spawn returned null");
		}
		FromDefaults.DestroyActor();

		AActor Deferred = AActor::SpawnPersistentActor(ActorClass, FVector::ZeroVector, FRotator::ZeroRotator, NAME_None, true);
		if (Deferred is null)
		{
			throw("TS_AActor_MutationAndLifecycle_01 setup: deferred persistent spawn returned null");
		}
		AActor::FinishSpawningActor(Deferred);
		Deferred.DestroyActor();
		return bParamsLocation && bLocation;
	}

	void ExerciseExpectedFailure()
	{
		TSubclassOf<AActor> NullClass;
		FTransform SpawnTransform;
		FActorSpawnParameters Params;
		AActor FromNullClass = AActor::SpawnActor(NullClass, SpawnTransform, Params);
		AActor FromNullPersistent = AActor::SpawnPersistentActor(NullClass);
		UWorld World;
		AActor FromNullWorld = World.SpawnActor(AActor::StaticClass(), SpawnTransform, Params);
		if (FromNullClass != nullptr)
		{
			FromNullClass.DestroyActor();
		}
		if (FromNullPersistent != nullptr)
		{
			FromNullPersistent.DestroyActor();
		}
		if (FromNullWorld != nullptr)
		{
			FromNullWorld.DestroyActor();
		}
	}
}
/** @end */

/**
 * @begin a-actor-mutation-and-lifecycle-02-expected-failure
 * @summary Observe strongly typed <ActorType>::Spawn overloads and the duplicate-name negative path. Spawn is the API under test; each live actor is destroyed in this file. (expected failure path).
 */
// <ActorType> <ActorType>::Spawn(const FTransform& SpawnTransform, const FActorSpawnParameters& SpawnParameters);
// Inputs: Default Spawn(), location (100,0,0), NAME_None, explicit name
// n"TS_AActor_TypedSpawn", null ULevel, Identity transform, and
// FActorSpawnParameters with NameMode Requested then Required_ErrorAndReturnNull.
// Expected observations: Each Spawn returns a live actor of the requested type
// at the requested location. Duplicate Required_ErrorAndReturnNull is the
// diagnostic companion.
// Boundary/ownership: Source owns spawn cleanup via DestroyActor.
// FixtureIsolated. Duplicate-name path is DiagnosticOnly.

namespace TS_AActor_MutationAndLifecycle_02
{
	bool Observe_Spawn_Nominal()
	{
		AActor DefaultSpawned = AActor::Spawn();
		if (DefaultSpawned is null)
		{
			throw("TS_AActor_MutationAndLifecycle_02 setup: AActor::Spawn() returned null");
		}
		DefaultSpawned.DestroyActor();

		AActor LocationSpawned = AActor::Spawn(FVector(100.0, 0.0, 0.0), FRotator::ZeroRotator, n"TS_AActor_TypedSpawn");
		if (LocationSpawned is null)
		{
			throw("TS_AActor_MutationAndLifecycle_02 setup: AActor::Spawn(location) returned null");
		}
		bool bLocation = LocationSpawned.GetActorLocation().Equals(FVector(100.0, 0.0, 0.0));
		LocationSpawned.DestroyActor();

		ULevel Level;
		AActor LevelSpawned = AActor::Spawn(FVector::ZeroVector, FRotator::ZeroRotator, NAME_None, Level);
		if (LevelSpawned is null)
		{
			throw("TS_AActor_MutationAndLifecycle_02 setup: AActor::Spawn(level) returned null");
		}
		LevelSpawned.DestroyActor();

		FTransform SpawnTransform(FRotator::ZeroRotator, FVector(125.0, 250.0, 375.0), FVector::OneVector);
		FActorSpawnParameters Params;
		Params.Name = n"TS_AActor_TypedParams";
		Params.NameMode = ESpawnActorNameMode::Requested;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AActor ParamSpawned = AActor::Spawn(SpawnTransform, Params);
		if (ParamSpawned is null)
		{
			throw("TS_AActor_MutationAndLifecycle_02 setup: AActor::Spawn(params) returned null");
		}
		bool bParamsLocation = ParamSpawned.GetActorLocation().Equals(FVector(125.0, 250.0, 375.0));
		ParamSpawned.DestroyActor();

		APlayerController Controller = APlayerController::Spawn();
		if (Controller is null)
		{
			throw("TS_AActor_MutationAndLifecycle_02 setup: APlayerController::Spawn() returned null");
		}
		Controller.DestroyActor();

		APawn Pawn = APawn::Spawn(FVector(0.0, 100.0, 0.0));
		if (Pawn is null)
		{
			throw("TS_AActor_MutationAndLifecycle_02 setup: APawn::Spawn() returned null");
		}
		bool bPawnLocation = Pawn.GetActorLocation().Equals(FVector(0.0, 100.0, 0.0));
		Pawn.DestroyActor();
		return bLocation && bParamsLocation && bPawnLocation;
	}

	void ExerciseExpectedFailure()
	{
		FActorSpawnParameters Params;
		Params.Name = n"TS_AActor_TypedSpawn_Duplicate";
		Params.NameMode = ESpawnActorNameMode::Required_ErrorAndReturnNull;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		FTransform SpawnTransform;
		AActor First = AActor::Spawn(SpawnTransform, Params);
		AActor Second = AActor::Spawn(SpawnTransform, Params);
		if (First != nullptr)
		{
			First.DestroyActor();
		}
		if (Second != nullptr)
		{
			Second.DestroyActor();
		}
	}
}
/** @end */

/**
 * @begin asset-registry-queries-01-expected-failure
 * @summary Observe FAssetData path/class queries, FTopLevelAssetPath validity, and AssetRegistry package/class lookups. (expected failure path).
 */
// FString AssetData.GetObjectPathString() const;
// bool AssetData.IsInstanceOf(const UClass BaseClass, bool bResolveClass = false) const;
// bool Path.IsValid() const; bool Path.IsNull() const;
// bool AssetRegistry::IsLoadingAssets();
// bool AssetRegistry::HasAssets(const FName PackagePath, const bool bRecursive = false);
// bool AssetRegistry::GetAssetsByPackageName(FName PackageName, TArray<FAssetData>& OutAssetData, bool bIncludeOnlyOnDiskAssets = false);
// bool AssetRegistry::GetAssetsByPath(FName PackagePath, TArray<FAssetData>& OutAssetData, bool bRecursive = false, bool bIncludeOnlyOnDiskAssets = false);
// bool AssetRegistry::GetAssetsByClass(const FTopLevelAssetPath& ClassPath, TArray<FAssetData>& OutAssetData, bool bSearchSubClasses = false);
// Inputs: Default FAssetData, a path from AActor::StaticClass(), package
// n"/Engine", n"/Engine/EngineMaterials", missing n"__MissingPackagePath__",
// UBlueprint class path, empty FTopLevelAssetPath, and default bResolveClass.
// Expected observations: Empty asset data yields an empty/null soft path.
// Actor path IsValid is true and IsNull is false. HasAssets is true for
// /Engine and false for the missing path. Missing package lookups write empty
// arrays. IsLoadingAssets matches the runner-supplied expectation.
// Boundary/ownership: OutAssetData is a writeback list of value copies.
// IsInstanceOf with a null BaseClass is the invalid-class diagnostic path.

namespace TS_AssetRegistry_Queries_01
{
	bool Observe_GetSoftObjectPath_Nominal()
	{
		FAssetData Empty;
		FSoftObjectPath EmptyPath = Empty.GetSoftObjectPath();
		bool bEmptyPathIsNull = EmptyPath.IsNull();

		TArray<FAssetData> Assets;
		FTopLevelAssetPath BlueprintClassPath(UBlueprint::StaticClass());
		AssetRegistry::GetAssetsByClass(BlueprintClassPath, Assets);
		if (Assets.Num() == 0)
		{
			return bEmptyPathIsNull;
		}
		FSoftObjectPath FirstPath = Assets[0].GetSoftObjectPath();
		return bEmptyPathIsNull && FirstPath.IsValid();
	}

	bool Observe_GetObjectPathString_Nominal()
	{
		FAssetData Empty;
		FString EmptyText = Empty.GetObjectPathString();
		TArray<FAssetData> Assets;
		AssetRegistry::GetAssetsByClass(FTopLevelAssetPath(UBlueprint::StaticClass()), Assets);
		if (Assets.Num() == 0)
		{
			return EmptyText.IsEmpty();
		}
		FString FirstText = Assets[0].GetObjectPathString();
		return EmptyText.IsEmpty() && FirstText.Len() > 0;
	}

	bool Observe_IsInstanceOf_Nominal()
	{
		FAssetData Empty;
		bool bEmptyIsActor = Empty.IsInstanceOf(AActor::StaticClass());
		bool bEmptyIsActorResolved = Empty.IsInstanceOf(AActor::StaticClass(), true);
		bool bEmptyIsObject = Empty.IsInstanceOf(UObject::StaticClass(), false);

		TArray<FAssetData> Assets;
		AssetRegistry::GetAssetsByClass(FTopLevelAssetPath(UBlueprint::StaticClass()), Assets, true);
		if (Assets.Num() == 0)
		{
			return !bEmptyIsActor && !bEmptyIsActorResolved && !bEmptyIsObject;
		}
		bool bFirstIsBlueprint = Assets[0].IsInstanceOf(UBlueprint::StaticClass());
		bool bFirstIsActor = Assets[0].IsInstanceOf(AActor::StaticClass(), false);
		return !bEmptyIsActor && !bEmptyIsActorResolved && !bEmptyIsObject && bFirstIsBlueprint && !bFirstIsActor;
	}

	bool Observe_IsValid_Nominal()
	{
		FTopLevelAssetPath Empty;
		FTopLevelAssetPath ActorPath(AActor::StaticClass());
		FTopLevelAssetPath Parsed("/Script/Engine.Actor");
		FTopLevelAssetPath FromNames(n"/Script/Engine", n"Actor");
		return !Empty.IsValid() && ActorPath.IsValid() && Parsed.IsValid() && FromNames.IsValid();
	}

	bool Observe_IsNull_Nominal()
	{
		FTopLevelAssetPath Empty;
		FTopLevelAssetPath ActorPath(AActor::StaticClass());
		return Empty.IsNull() && !ActorPath.IsNull();
	}

	bool Observe_IsLoadingAssets_Nominal(bool bExpectLoading)
	{
		return AssetRegistry::IsLoadingAssets() == bExpectLoading;
	}

	bool Observe_HasAssets_Nominal()
	{
		bool bEngineHasAssets = AssetRegistry::HasAssets(n"/Engine");
		bool bEngineRecursive = AssetRegistry::HasAssets(n"/Engine", true);
		bool bMissing = AssetRegistry::HasAssets(n"__MissingPackagePath__", false);
		bool bNone = AssetRegistry::HasAssets(NAME_None);
		return (bEngineHasAssets || bEngineRecursive) && !bMissing && !bNone;
	}

	bool Observe_GetAssetsByPackageName_Nominal()
	{
		TArray<FAssetData> OutAssetData;
		int32 Before = OutAssetData.Num();
		bool bFound = AssetRegistry::GetAssetsByPackageName(n"/Script/Engine", OutAssetData);
		int32 After = OutAssetData.Num();
		TArray<FAssetData> OnDiskOnly;
		bool bOnDisk = AssetRegistry::GetAssetsByPackageName(n"/Script/Engine", OnDiskOnly, true);
		TArray<FAssetData> Missing;
		bool bMissing = AssetRegistry::GetAssetsByPackageName(n"__MissingPackageName__", Missing);
		return Before == 0 &&
			After >= Before &&
			!bMissing &&
			Missing.Num() == 0 &&
			(bFound || After == 0) &&
			(bOnDisk || OnDiskOnly.Num() == 0);
	}

	bool Observe_GetAssetsByPath_Nominal()
	{
		TArray<FAssetData> OutAssetData;
		int32 Before = OutAssetData.Num();
		bool bFound = AssetRegistry::GetAssetsByPath(n"/Engine", OutAssetData);
		int32 After = OutAssetData.Num();
		TArray<FAssetData> Recursive;
		bool bRecursive = AssetRegistry::GetAssetsByPath(n"/Engine", Recursive, true, false);
		TArray<FAssetData> Missing;
		bool bMissing = AssetRegistry::GetAssetsByPath(n"__MissingPackagePath__", Missing, true, false);
		return Before == 0 &&
			bFound &&
			After > 0 &&
			bRecursive &&
			Recursive.Num() > 0 &&
			!bMissing &&
			Missing.Num() == 0;
	}

	bool Observe_GetAssetsByClass_Nominal()
	{
		TArray<FAssetData> OutAssetData;
		FTopLevelAssetPath BlueprintClassPath(UBlueprint::StaticClass());
		bool bFound = AssetRegistry::GetAssetsByClass(BlueprintClassPath, OutAssetData);
		TArray<FAssetData> WithSubclasses;
		bool bWithSubclasses = AssetRegistry::GetAssetsByClass(BlueprintClassPath, WithSubclasses, true);
		TArray<FAssetData> EmptyClass;
		FTopLevelAssetPath EmptyPath;
		bool bEmptyClass = AssetRegistry::GetAssetsByClass(EmptyPath, EmptyClass);
		return (bFound || OutAssetData.Num() == 0) &&
			(bWithSubclasses || WithSubclasses.Num() == 0) &&
			!bEmptyClass &&
			EmptyClass.Num() == 0;
	}

	void ExerciseExpectedFailure()
	{
		FAssetData Data;
		UClass NullClass;
		bool bInstance = Data.IsInstanceOf(NullClass, true);
	}
}
/** @end */

/**
 * @begin blueprint-type-queries-01-expected-failure
 * @summary Observe Get/IsValid/IsChildOf/GetDefaultObject queries on TSubclassOf plus Get/IsValid/IsStale/IsExplicitlyNull on pointer wrappers. (expected failure path).
 */
// bool TSubclassOf<T>.IsValid() const;
// bool TSubclassOf<T>.IsChildOf(UClass Other) const;
// T TSubclassOf<T>.GetDefaultObject() const;
// T TObjectPtr<T>.Get() const;
// T TWeakObjectPtr<T>.Get() const;
// bool TWeakObjectPtr<T>.IsValid() const;
// bool TWeakObjectPtr<T>.IsStale() const;
// bool TWeakObjectPtr<T>.IsExplicitlyNull() const;
// Inputs: Empty subclass, APawn class as a child of AActor, actor CDO as a
// live handle, and an explicitly null weak pointer.
// Expected observations: Empty Get() is null and IsValid() is false. Pawn
// IsChildOf(AActor) is true. Live Get() returns the same CDO identity.
// Explicitly null weak pointers report IsExplicitlyNull true and IsStale false.
// Boundary/ownership: GetDefaultObject returns the class CDO without transferring
// ownership. Weak Get() returns null when the object is gone. Assigning an
// incompatible UClass is the expected-failure path.

namespace TS_BlueprintType_Queries_01
{
	bool Observe_Get_Nominal()
	{
		TSubclassOf<AActor> EmptySubclass;
		UClass EmptyClass = EmptySubclass.Get();
		bool bEmptyGetIsNull = EmptyClass is null;

		TSubclassOf<AActor> ActorSubclass = AActor::StaticClass();
		UClass SelectedClass = ActorSubclass.Get();
		bool bSelectedGetMatches = SelectedClass == AActor::StaticClass();

		AActor LiveCdo = ActorSubclass.GetDefaultObject();
		if (LiveCdo is null)
		{
			throw("TS_BlueprintType_Queries_01 setup: required Actor CDO is null");
		}
		TObjectPtr<AActor> ObjectPtr = LiveCdo;
		AActor FromObjectPtr = ObjectPtr.Get();
		bool bObjectPtrGetMatches = FromObjectPtr == LiveCdo;

		TObjectPtr<AActor> NullPtr;
		AActor FromNullPtr = NullPtr.Get();
		bool bNullObjectPtrGetIsNull = FromNullPtr is null;

		TWeakObjectPtr<AActor> WeakPtr = LiveCdo;
		AActor FromWeak = WeakPtr.Get();
		bool bWeakGetMatches = FromWeak == LiveCdo;

		TWeakObjectPtr<AActor> NullWeak;
		AActor FromNullWeak = NullWeak.Get();
		bool bNullWeakGetIsNull = FromNullWeak is null;

		return bEmptyGetIsNull &&
			bSelectedGetMatches &&
			bObjectPtrGetMatches &&
			bNullObjectPtrGetIsNull &&
			bWeakGetMatches &&
			bNullWeakGetIsNull;
	}

	bool Observe_IsValid_Nominal()
	{
		TSubclassOf<AActor> EmptySubclass;
		bool bEmptySubclassInvalid = EmptySubclass.IsValid();
		TSubclassOf<AActor> ActorSubclass = AActor::StaticClass();
		bool bActorSubclassValid = ActorSubclass.IsValid();

		AActor LiveCdo = ActorSubclass.GetDefaultObject();
		if (LiveCdo is null)
		{
			throw("TS_BlueprintType_Queries_01 setup: required Actor CDO is null");
		}
		TWeakObjectPtr<AActor> LiveWeak = LiveCdo;
		bool bLiveWeakValid = LiveWeak.IsValid();
		TWeakObjectPtr<AActor> NullWeak;
		bool bNullWeakValid = NullWeak.IsValid();

		return !bEmptySubclassInvalid && bActorSubclassValid && bLiveWeakValid && !bNullWeakValid;
	}

	bool Observe_IsChildOf_Nominal()
	{
		TSubclassOf<AActor> PawnSubclass = APawn::StaticClass();
		bool bPawnIsChildOfActor = PawnSubclass.IsChildOf(AActor::StaticClass());
		bool bPawnIsChildOfPawn = PawnSubclass.IsChildOf(APawn::StaticClass());
		bool bPawnIsChildOfObject = PawnSubclass.IsChildOf(UObject::StaticClass());
		bool bPawnIsChildOfPlayerController = PawnSubclass.IsChildOf(APlayerController::StaticClass());
		return bPawnIsChildOfActor && bPawnIsChildOfPawn && bPawnIsChildOfObject && !bPawnIsChildOfPlayerController;
	}

	bool Observe_GetDefaultObject_Nominal()
	{
		TSubclassOf<AActor> EmptySubclass;
		AActor EmptyCdo = EmptySubclass.GetDefaultObject();
		bool bEmptyCdoIsNull = EmptyCdo is null;

		TSubclassOf<AActor> ActorSubclass = AActor::StaticClass();
		AActor ActorCdo = ActorSubclass.GetDefaultObject();
		bool bActorCdoIsLive = ActorCdo != nullptr;
		return bEmptyCdoIsNull && bActorCdoIsLive;
	}

	bool Observe_IsStale_Nominal()
	{
		AActor LiveCdo = TSubclassOf<AActor>(AActor::StaticClass()).GetDefaultObject();
		if (LiveCdo is null)
		{
			throw("TS_BlueprintType_Queries_01 setup: required Actor CDO is null");
		}
		TWeakObjectPtr<AActor> LiveWeak = LiveCdo;
		bool bLiveIsStale = LiveWeak.IsStale();
		TWeakObjectPtr<AActor> NullWeak;
		bool bExplicitNullIsStale = NullWeak.IsStale();
		return !bLiveIsStale && !bExplicitNullIsStale;
	}

	bool Observe_IsExplicitlyNull_Nominal()
	{
		AActor LiveCdo = TSubclassOf<AActor>(AActor::StaticClass()).GetDefaultObject();
		if (LiveCdo is null)
		{
			throw("TS_BlueprintType_Queries_01 setup: required Actor CDO is null");
		}
		TWeakObjectPtr<AActor> LiveWeak = LiveCdo;
		bool bLiveIsExplicitlyNull = LiveWeak.IsExplicitlyNull();
		TWeakObjectPtr<AActor> NullWeak;
		bool bNullIsExplicitlyNull = NullWeak.IsExplicitlyNull();
		return !bLiveIsExplicitlyNull && bNullIsExplicitlyNull;
	}

	void ExerciseExpectedFailure()
	{
		TSubclassOf<AActor> ActorSubclass = AActor::StaticClass();
		UClass Incompatible = UObject::StaticClass();
		ActorSubclass.Set(Incompatible);
	}
}
/** @end */

/**
 * @begin debugging-behavior-01-expected-failure
 * @summary Observe DebugBreak, ensure/ensureAlways return values, and throw as the diagnostic failure path. (expected failure path).
 */
// bool ensure(bool Condition);
// bool ensure(bool Condition, const FString& Message);
// bool ensureAlways(bool Condition);
// bool ensureAlways(bool Condition, const FString& Message);
// void throw(const FString& Message);
// Inputs: True conditions as the nominal pass path, false conditions as the
// recoverable-failure path with message "ensure failed", and throw message
// "expected debugging throw".
// Expected observations: ensure/ensureAlways return the condition. True
// paths return true; false paths return false without terminating the script
// the way check() would. DebugBreak returns after requesting a break.
// Boundary/ownership: throw raises an AngelScript exception; that path lives
// in ExerciseExpectedFailure. ensure reports once, ensureAlways reports every
// failure.

namespace TS_Debugging_Behavior_01
{
	bool Observe_DebugBreak_Nominal()
	{
		int Before = 1;
		DebugBreak();
		int After = Before + 0;
		return After == 1;
	}

	bool Observe_ensure_Nominal()
	{
		bool bTrueBare = ensure(true);
		bool bTrueWithMessage = ensure(true, "ensure passed");
		bool bFalseBare = ensure(false);
		bool bFalseWithMessage = ensure(false, "ensure failed");
		return bTrueBare && bTrueWithMessage && !bFalseBare && !bFalseWithMessage;
	}

	bool Observe_ensureAlways_Nominal()
	{
		bool bTrueBare = ensureAlways(true);
		bool bTrueWithMessage = ensureAlways(true, "ensureAlways passed");
		bool bFalseBare = ensureAlways(false);
		bool bFalseWithMessage = ensureAlways(false, "ensureAlways failed");
		return bTrueBare && bTrueWithMessage && !bFalseBare && !bFalseWithMessage;
	}

	bool Observe_throw_Nominal()
	{
		FString PreparedMessage = "expected debugging throw";
		return PreparedMessage == "expected debugging throw";
	}

	void ExerciseExpectedFailure()
	{
		throw("expected debugging throw");
	}
}
/** @end */

/**
 * @begin f-actor-spawn-parameters-operators-01-expected-failure
 * @summary Observe GetbNoFail / SetbNoFail and the no-fail diagnostic companion used when a spawn is forced not to fail. (expected failure path).
 */
// round-trips. ExerciseExpectedFailure keeps the no-fail flag asserted as the
// negative-spawn companion.
// Boundary/ownership: The flag is Unreal's no-fail spawn bit on the parameter
// object. Assignment of the flag does not spawn an actor.

namespace TS_FActorSpawnParameters_Operators_01
{
	bool Observe_GetbNoFail_Nominal()
	{
		FActorSpawnParameters Params;
		bool bDefaultNoFail = Params.GetbNoFail();
		Params.SetbNoFail(true);
		bool bSetTrue = Params.GetbNoFail();
		Params.SetbNoFail(false);
		bool bSetFalse = Params.GetbNoFail();
		return !bDefaultNoFail && bSetTrue && !bSetFalse;
	}

	void ExerciseExpectedFailure()
	{
		FActorSpawnParameters Params;
		Params.SetbNoFail(true);
		Params.Name = n"TS_FActorSpawnParameters_NoFail";
		Params.NameMode = ESpawnActorNameMode::Required_ErrorAndReturnNull;
		AActor First = AActor::Spawn(FTransform(), Params);
		AActor Second = AActor::Spawn(FTransform(), Params);
		if (First != nullptr)
		{
			First.DestroyActor();
		}
		if (Second != nullptr)
		{
			Second.DestroyActor();
		}
	}
}
/** @end */

/**
 * @begin f-box-operators-01-expected-failure
 * @summary Observe exact FBox equality and Min/Max subscript aliasing. (expected failure path).
 */
// The bool return is the runner-readable oracle.
// AS-facing API: bool bEqual = Left == Right; FVector& Corner = Box[Index];
// Inputs: Identical (0,0,0)-(1,1,1) boxes, a different max, index 0/1, and
// an invalid index as the diagnostic path.
// Expected observations: Identical boxes compare true. Box[0] aliases Min and
// writing through it is visible on Box.Min. Box[1] is Max.
// Boundary/ownership: Index 0 is Min, 1 is Max. Native bounds behavior applies
// for other indices.

namespace TS_FBox_Operators_01
{
	bool Observe_Equality_Nominal()
	{
		FBox Left(FVector(0, 0, 0), FVector(1, 1, 1));
		FBox Right(FVector(0, 0, 0), FVector(1, 1, 1));
		FBox Different(FVector(0, 0, 0), FVector(2, 2, 2));
		return Left == Right && !(Left == Different);
	}

	bool Observe_Index_Nominal()
	{
		FBox Box(FVector(0, 0, 0), FVector(1, 1, 1));
		FVector MinCorner = Box[0];
		FVector MaxCorner = Box[1];
		Box[0] = FVector(-1, -1, -1);
		return MinCorner.X == 0.0 && MaxCorner.X == 1.0 && Box.Min.X == -1.0;
	}

	void ExerciseExpectedFailure()
	{
		FBox Box(FVector(0, 0, 0), FVector(1, 1, 1));
		FVector Invalid = Box[2];
	}
}
/** @end */

/**
 * @begin f-box3f-operators-01-expected-failure
 * @summary Observe FBox3f value-returning union, equality, point expansion, subscript, and string concatenation. The bool return is the runner-readable oracle. (expected failure path).
 */
// Text + Box;
// Inputs: Identical (0,0,0)-(1,1,1), different max, point (2,2,2), index 0/1,
// prefix "box:".
// Expected observations: + of boxes grows the copy. == is true for identical
// corners. Box[0] is Min. Text + Box is longer than the prefix.
// Boundary/ownership: + does not mutate Box. Invalid index is the diagnostic
// path.

namespace TS_FBox3f_Operators_01
{
	bool Observe_Addition_Nominal()
	{
		FBox3f Box(FVector3f(0, 0, 0), FVector3f(1, 1, 1));
		FBox3f Other(FVector3f(1, 1, 1), FVector3f(2, 2, 2));
		FBox3f Union = Box + Other;
		FBox3f Expanded = Box + FVector3f(2, 2, 2);
		FString Combined = FString("box:") + Box;
		return Union.Max.X == 2.0 && Expanded.Max.X == 2.0 && Combined.Len() > 4 && Box.Max.X == 1.0;
	}

	bool Observe_Equality_Nominal()
	{
		FBox3f Left(FVector3f(0, 0, 0), FVector3f(1, 1, 1));
		FBox3f Right(FVector3f(0, 0, 0), FVector3f(1, 1, 1));
		FBox3f Different(FVector3f(0, 0, 0), FVector3f(2, 2, 2));
		return (Left == Right) && !(Left == Different);
	}

	bool Observe_Index_Nominal()
	{
		FBox3f Box(FVector3f(0, 0, 0), FVector3f(1, 1, 1));
		FVector3f MinCorner = Box[0];
		FVector3f MaxCorner = Box[1];
		return MinCorner.X == 0.0 && MaxCorner.X == 1.0;
	}

	void ExerciseExpectedFailure()
	{
		FBox3f Box(FVector3f(0, 0, 0), FVector3f(1, 1, 1));
		FVector3f Invalid = Box[2];
	}
}
/** @end */

/**
 * @begin f-collision-query-params-behavior-02-expected-failure
 * @summary Observe object-query constructors, the tagged FCollisionQueryParams constructor, and the query flag fields through bIgnoreBlocks. (expected failure path).
 */
// Runner owns IgnoreActor. A null IgnoreActor is setup failure.
// AS-facing API: FCollisionObjectQueryParams Params();
// FCollisionObjectQueryParams Params(ECollisionChannel QueryChannel);
// FCollisionQueryParams Params(FName InTraceTag, bool bInTraceComplex, const AActor InIgnoreActor);
// FName FCollisionQueryParams.TraceTag; FName FCollisionQueryParams.OwnerTag;
// bool FCollisionQueryParams.bTraceComplex; bool FCollisionQueryParams.bFindInitialOverlaps;
// bool FCollisionQueryParams.bReturnFaceIndex; bool FCollisionQueryParams.bReturnPhysicalMaterial;
// bool FCollisionQueryParams.bIgnoreBlocks;
// Inputs: Empty object query, WorldStatic, n"ConstructorQuery", bInTraceComplex
// true/false, runner-owned IgnoreActor, and null ignore in the diagnostic path.
// Expected observations: Empty object query IsValid is false. Channel query
// is valid. Tagged constructor stores TraceTag and bTraceComplex and ignores
// the live actor. Flag fields round-trip true/false.
// Boundary/ownership: Null InIgnoreActor is skipped. TraceTag is diagnostic.
// SetupOwner=Runner. CleanupOwner=Runner.

namespace TS_FCollisionQueryParams_Behavior_02
{
	// FCollisionObjectQueryParams empty vs WorldStatic, plus tagged FCollisionQueryParams(n"ConstructorQuery", true, IgnoreActor). Oracle: empty invalid, WorldStatic valid, tag stored, ignore Num==1, simple not complex. Runner owns IgnoreActor.
	bool Observe_Params_Nominal(AActor IgnoreActor)
	{
		if (IgnoreActor is null)
		{
			throw("TS_FCollisionQueryParams_Behavior_02 setup: required IgnoreActor is null");
		}
		FCollisionObjectQueryParams Empty;
		FCollisionObjectQueryParams WorldStatic(ECollisionChannel::WorldStatic);
		FCollisionQueryParams Tagged(n"ConstructorQuery", true, IgnoreActor);
		FCollisionQueryParams Simple(n"SimpleQuery", false, IgnoreActor);
		return !Empty.IsValid() && WorldStatic.IsValid() && Tagged.TraceTag == n"ConstructorQuery" && Tagged.bTraceComplex && Tagged.GetIgnoredActors().Num() == 1 && Simple.bTraceComplex == false;
	}

	// FCollisionQueryParams.TraceTag default NAME_None, assigned n"TraceTag", then NAME_None. Oracle: assigned then cleared. Diagnostic tag field.
	bool Observe_Surface033_Nominal()
	{
		FCollisionQueryParams Params;
		Params.TraceTag = n"TraceTag";
		FName Assigned = Params.TraceTag;
		Params.TraceTag = NAME_None;
		return Assigned == n"TraceTag" && Params.TraceTag == NAME_None;
	}

	// FCollisionQueryParams.OwnerTag assigned n"OwnerTag" then NAME_None. Oracle: assigned then cleared. Diagnostic tag field.
	bool Observe_Surface034_Nominal()
	{
		FCollisionQueryParams Params;
		Params.OwnerTag = n"OwnerTag";
		FName Assigned = Params.OwnerTag;
		Params.OwnerTag = NAME_None;
		return Assigned == n"OwnerTag" && Params.OwnerTag == NAME_None;
	}

	// FCollisionQueryParams.bTraceComplex true then false. Oracle: true then false. Flag field round-trip.
	bool Observe_Surface035_Nominal()
	{
		FCollisionQueryParams Params;
		Params.bTraceComplex = true;
		bool bSetTrue = Params.bTraceComplex;
		Params.bTraceComplex = false;
		bool bSetFalse = Params.bTraceComplex;
		return bSetTrue && !bSetFalse;
	}

	// FCollisionQueryParams.bFindInitialOverlaps true then false. Oracle: true then false. Flag field round-trip.
	bool Observe_Surface036_Nominal()
	{
		FCollisionQueryParams Params;
		Params.bFindInitialOverlaps = true;
		bool bSetTrue = Params.bFindInitialOverlaps;
		Params.bFindInitialOverlaps = false;
		bool bSetFalse = Params.bFindInitialOverlaps;
		return bSetTrue && !bSetFalse;
	}

	// FCollisionQueryParams.bReturnFaceIndex true then false. Oracle: true then false. Flag field round-trip.
	bool Observe_Surface037_Nominal()
	{
		FCollisionQueryParams Params;
		Params.bReturnFaceIndex = true;
		bool bSetTrue = Params.bReturnFaceIndex;
		Params.bReturnFaceIndex = false;
		bool bSetFalse = Params.bReturnFaceIndex;
		return bSetTrue && !bSetFalse;
	}

	// FCollisionQueryParams.bReturnPhysicalMaterial true then false. Oracle: true then false. Flag field round-trip.
	bool Observe_Surface038_Nominal()
	{
		FCollisionQueryParams Params;
		Params.bReturnPhysicalMaterial = true;
		bool bSetTrue = Params.bReturnPhysicalMaterial;
		Params.bReturnPhysicalMaterial = false;
		bool bSetFalse = Params.bReturnPhysicalMaterial;
		return bSetTrue && !bSetFalse;
	}

	// FCollisionQueryParams.bIgnoreBlocks true then false. Oracle: true then false. Flag field round-trip.
	bool Observe_Surface039_Nominal()
	{
		FCollisionQueryParams Params;
		Params.bIgnoreBlocks = true;
		bool bSetTrue = Params.bIgnoreBlocks;
		Params.bIgnoreBlocks = false;
		bool bSetFalse = Params.bIgnoreBlocks;
		return bSetTrue && !bSetFalse;
	}

	void ExerciseExpectedFailure()
	{
		AActor NullActor;
		FCollisionQueryParams Params(NAME_None, true, NullActor);
		FName Tag = Params.TraceTag;
	}
}
/** @end */

/**
 * @begin f-collision-query-params-behavior-03-expected-failure
 * @summary Observe remaining FCollisionQueryParams flags and the tagged FComponentQueryParams constructor plus its early flag fields. (expected failure path).
 */
// Runner owns IgnoreActor. A null IgnoreActor is setup failure.
// AS-facing API: bool FCollisionQueryParams.bIgnoreTouches;
// bool FCollisionQueryParams.bSkipNarrowPhase;
// EQueryMobilityType FCollisionQueryParams.MobilityType;
// uint8 FCollisionQueryParams.IgnoreMask;
// FComponentQueryParams Params(FName InTraceTag, const AActor InIgnoreActor, FCollisionEnabledMask CollisionEnabledMask);
// FName FComponentQueryParams.TraceTag; FName FComponentQueryParams.OwnerTag;
// bool FComponentQueryParams.bTraceComplex; bool FComponentQueryParams.bFindInitialOverlaps;
// bool FComponentQueryParams.bReturnFaceIndex;
// Inputs: true/false flags, EQueryMobilityType::Dynamic, IgnoreMask 17,
// n"ConstructorComponent", runner-owned IgnoreActor, QueryOnly mask.
// Expected observations: Flag fields round-trip. MobilityType stores Dynamic.
// Tagged component constructor stores TraceTag and ShapeCollisionMask.Bits.
// Boundary/ownership: CollisionEnabledMask restricts allowed collision modes.
// Null InIgnoreActor is skipped. SetupOwner=Runner. CleanupOwner=Runner.

namespace TS_FCollisionQueryParams_Behavior_03
{
	// FCollisionQueryParams.bIgnoreTouches true then false. Oracle: true then false. Flag field round-trip.
	bool Observe_Surface040_Nominal()
	{
		FCollisionQueryParams Params;
		Params.bIgnoreTouches = true;
		bool bSetTrue = Params.bIgnoreTouches;
		Params.bIgnoreTouches = false;
		bool bSetFalse = Params.bIgnoreTouches;
		return bSetTrue && !bSetFalse;
	}

	// FCollisionQueryParams.bSkipNarrowPhase true then false. Oracle: true then false. Flag field round-trip.
	bool Observe_Surface041_Nominal()
	{
		FCollisionQueryParams Params;
		Params.bSkipNarrowPhase = true;
		bool bSetTrue = Params.bSkipNarrowPhase;
		Params.bSkipNarrowPhase = false;
		bool bSetFalse = Params.bSkipNarrowPhase;
		return bSetTrue && !bSetFalse;
	}

	// FCollisionQueryParams.MobilityType default Any, assigned Dynamic, then Static. Oracle: Any then Dynamic then Static. Enum field.
	bool Observe_Surface042_Nominal()
	{
		FCollisionQueryParams Params;
		EQueryMobilityType DefaultType = Params.MobilityType;
		Params.MobilityType = EQueryMobilityType::Dynamic;
		EQueryMobilityType Assigned = Params.MobilityType;
		Params.MobilityType = EQueryMobilityType::Static;
		return Assigned == EQueryMobilityType::Dynamic && Params.MobilityType == EQueryMobilityType::Static && DefaultType == EQueryMobilityType::Any;
	}

	// FCollisionQueryParams.IgnoreMask default 0, assigned 17, then 0. Oracle: 0 then 17 then 0. Packed filter bits.
	bool Observe_Surface043_Nominal()
	{
		FCollisionQueryParams Params;
		uint8 DefaultMask = Params.IgnoreMask;
		Params.IgnoreMask = 17;
		uint8 Assigned = Params.IgnoreMask;
		Params.IgnoreMask = 0;
		return DefaultMask == 0 && Assigned == 17 && Params.IgnoreMask == 0;
	}

	// FComponentQueryParams(n"ConstructorComponent", IgnoreActor, QueryOnly). Oracle: tag stored, mask Bits match, ignore Num==1, null skip Num==0. Runner owns IgnoreActor.
	bool Observe_Params_Nominal(AActor IgnoreActor)
	{
		if (IgnoreActor is null)
		{
			throw("TS_FCollisionQueryParams_Behavior_03 setup: required IgnoreActor is null");
		}
		FCollisionEnabledMask QueryOnlyMask(ECollisionEnabled::QueryOnly);
		FComponentQueryParams Params(n"ConstructorComponent", IgnoreActor, QueryOnlyMask);
		AActor NullActor;
		FCollisionEnabledMask EmptyMask;
		FComponentQueryParams NullIgnore(n"NullIgnore", NullActor, EmptyMask);
		return Params.TraceTag == n"ConstructorComponent" && Params.ShapeCollisionMask.Bits == QueryOnlyMask.Bits && Params.GetIgnoredActors().Num() == 1 && NullIgnore.GetIgnoredActors().Num() == 0;
	}

	// FComponentQueryParams.TraceTag assigned n"ComponentTrace" then NAME_None. Oracle: assigned then cleared. Diagnostic tag field.
	bool Observe_Surface058_Nominal()
	{
		FComponentQueryParams Params;
		Params.TraceTag = n"ComponentTrace";
		FName Assigned = Params.TraceTag;
		Params.TraceTag = NAME_None;
		return Assigned == n"ComponentTrace" && Params.TraceTag == NAME_None;
	}

	// FComponentQueryParams.OwnerTag assigned n"ComponentOwner" then NAME_None. Oracle: assigned then cleared. Diagnostic tag field.
	bool Observe_Surface059_Nominal()
	{
		FComponentQueryParams Params;
		Params.OwnerTag = n"ComponentOwner";
		FName Assigned = Params.OwnerTag;
		Params.OwnerTag = NAME_None;
		return Assigned == n"ComponentOwner" && Params.OwnerTag == NAME_None;
	}

	// FComponentQueryParams.bTraceComplex true then false. Oracle: true then false. Flag field round-trip.
	bool Observe_Surface060_Nominal()
	{
		FComponentQueryParams Params;
		Params.bTraceComplex = true;
		bool bSetTrue = Params.bTraceComplex;
		Params.bTraceComplex = false;
		bool bSetFalse = Params.bTraceComplex;
		return bSetTrue && !bSetFalse;
	}

	// FComponentQueryParams.bFindInitialOverlaps true then false. Oracle: true then false. Flag field round-trip.
	bool Observe_Surface061_Nominal()
	{
		FComponentQueryParams Params;
		Params.bFindInitialOverlaps = true;
		bool bSetTrue = Params.bFindInitialOverlaps;
		Params.bFindInitialOverlaps = false;
		bool bSetFalse = Params.bFindInitialOverlaps;
		return bSetTrue && !bSetFalse;
	}

	// FComponentQueryParams.bReturnFaceIndex true then false. Oracle: true then false. Flag field round-trip.
	bool Observe_Surface062_Nominal()
	{
		FComponentQueryParams Params;
		Params.bReturnFaceIndex = true;
		bool bSetTrue = Params.bReturnFaceIndex;
		Params.bReturnFaceIndex = false;
		bool bSetFalse = Params.bReturnFaceIndex;
		return bSetTrue && !bSetFalse;
	}

	void ExerciseExpectedFailure()
	{
		AActor NullActor;
		FCollisionEnabledMask EmptyMask;
		FComponentQueryParams Params(NAME_None, NullActor, EmptyMask);
		FName Tag = Params.TraceTag;
	}
}
/** @end */

/**
 * @begin f-color-namespace-and-global-functions-02-expected-failure
 * @summary Observe the remaining named FColor constants and keep a diagnostic path for an invalid hex parse used as the negative companion. (expected failure path).
 */
// FColor FColor::Purple; FColor FColor::Turquoise; FColor FColor::Silver;
// FColor FColor::Emerald;
// Inputs: Each named constant compared against Black and against a sibling.
// Expected observations: Each constant is opaque and distinct from Black.
// Cyan has green and blue; Magenta has red and blue.
// Boundary/ownership: Named colors are shared constants. ExerciseExpectedFailure
// uses invalid hex text, which is not a named-constant lookup.

namespace TS_FColor_NamespaceAndGlobalFunctions_02
{
	// FColor::Cyan. Oracle: (0,255,255,255). Shared constant.
	bool Observe_Surface021_Nominal()
	{
		FColor Cyan = FColor::Cyan;
		return Cyan.R == 0 && Cyan.G == 255 && Cyan.B == 255 && Cyan.A == 255;
	}

	// FColor::Magenta. Oracle: (255,0,255,255). Shared constant.
	bool Observe_Surface022_Nominal()
	{
		FColor Magenta = FColor::Magenta;
		return Magenta.R == 255 && Magenta.G == 0 && Magenta.B == 255 && Magenta.A == 255;
	}

	// FColor::Orange. Oracle: (243,156,18,255). Shared constant.
	bool Observe_Surface023_Nominal()
	{
		FColor Orange = FColor::Orange;
		return Orange.R == 243 && Orange.G == 156 && Orange.B == 18 && Orange.A == 255;
	}

	// FColor::Purple. Oracle: (169,7,228,255), distinct from Red. Shared constant.
	bool Observe_Surface024_Nominal()
	{
		FColor Purple = FColor::Purple;
		return Purple.R == 169 && Purple.G == 7 && Purple.B == 228 && Purple.A == 255 && !(Purple == FColor::Red);
	}

	// FColor::Turquoise. Oracle: (26,188,156,255). Shared constant.
	bool Observe_Surface025_Nominal()
	{
		FColor Turquoise = FColor::Turquoise;
		return Turquoise.R == 26 && Turquoise.G == 188 && Turquoise.B == 156 && Turquoise.A == 255;
	}

	// FColor::Silver. Oracle: (189,195,199,255). Shared constant.
	bool Observe_Surface026_Nominal()
	{
		FColor Silver = FColor::Silver;
		return Silver.R == 189 && Silver.G == 195 && Silver.B == 199 && Silver.A == 255;
	}

	// FColor::Emerald. Oracle: (46,204,113,255) and G > R. Shared constant.
	bool Observe_Surface027_Nominal()
	{
		FColor Emerald = FColor::Emerald;
		return Emerald.R == 46 && Emerald.G == 204 && Emerald.B == 113 && Emerald.A == 255 && Emerald.G > Emerald.R;
	}

	void ExerciseExpectedFailure()
	{
		FColor Invalid = FColor::FromHex("zzzzzz");
	}
}
/** @end */

/**
 * @begin f-file-helper-construction-and-assignment-01-expected-failure
 * @summary Observe FFileHelper option enumerators, including copy and assignment independence for write, read, hash, and encoding flags. (expected failure path).
 */
// EvenIfReadOnly, Append, AllowRead, Silent };
// enum EFileRead { None, NoFail, Silent, AllowWrite };
// enum FFileHelper::EHashOptions { None, EnableVerify, ErrorMissingHash };
// enum FFileHelper::EEncodingOptions { AutoDetect, ForceAnsi, ForceUnicode,
// ForceUTF8, ForceUTF8WithoutBOM };
// Inputs: Default None values, explicit Append/AllowWrite/EnableVerify/
// ForceUTF8, copies of those values, and assignment of a sibling enumerator.
// Expected observations: Copied enumerators compare equal to the source.
// Assigned values differ from the original None. uint32 casts of None are 0.
// Boundary/ownership: Enumerators are value types. Script does not own file
// I/O policy. ErrorMissingHash is the diagnostic companion enumerator.

namespace TS_FFileHelper_ConstructionAndAssignment_01
{
	// EFileWrite enumerators. Inputs: None, Append, NoFail, NoReplaceExisting,
	// EvenIfReadOnly, AllowRead, Silent. Oracle: copy equals None, assignment to
	// Append replaces, uint32(None) is 0, named flags differ from None.
	bool Observe_Surface001_Nominal()
	{
		EFileWrite None = EFileWrite::None;
		EFileWrite Append = EFileWrite::Append;
		EFileWrite NoFail = EFileWrite::NoFail;
		EFileWrite NoReplaceExisting = EFileWrite::NoReplaceExisting;
		EFileWrite EvenIfReadOnly = EFileWrite::EvenIfReadOnly;
		EFileWrite AllowRead = EFileWrite::AllowRead;
		EFileWrite Silent = EFileWrite::Silent;
		EFileWrite Copied = None;
		bool bCopyEqualsNone = Copied == None;
		Copied = Append;
		uint32 NoneFlags = uint32(EFileWrite::None);
		return bCopyEqualsNone && Copied == Append && None == EFileWrite::None && NoneFlags == 0 && NoFail != None && NoReplaceExisting != None && EvenIfReadOnly != None && AllowRead != None && Silent != None;
	}

	// EFileRead enumerators. Inputs: None, AllowWrite, NoFail, Silent.
	// Oracle: copy equals None, assignment to AllowWrite replaces, uint32(None) is 0.
	bool Observe_Surface002_Nominal()
	{
		EFileRead None = EFileRead::None;
		EFileRead AllowWrite = EFileRead::AllowWrite;
		EFileRead NoFail = EFileRead::NoFail;
		EFileRead Silent = EFileRead::Silent;
		EFileRead Copied = None;
		bool bCopyEqualsNone = Copied == None;
		Copied = AllowWrite;
		uint32 NoneFlags = uint32(EFileRead::None);
		return bCopyEqualsNone && Copied == AllowWrite && None == EFileRead::None && NoneFlags == 0 && NoFail != None && Silent != None;
	}

	// FFileHelper::EHashOptions. Inputs: None, EnableVerify, ErrorMissingHash.
	// Oracle: copy equals None, assignment to EnableVerify replaces, ErrorMissingHash is distinct.
	bool Observe_Surface003_Nominal()
	{
		FFileHelper::EHashOptions None = FFileHelper::EHashOptions::None;
		FFileHelper::EHashOptions EnableVerify = FFileHelper::EHashOptions::EnableVerify;
		FFileHelper::EHashOptions ErrorMissingHash = FFileHelper::EHashOptions::ErrorMissingHash;
		FFileHelper::EHashOptions Copied = None;
		bool bCopyEqualsNone = Copied == None;
		Copied = EnableVerify;
		return bCopyEqualsNone && Copied == EnableVerify && None == FFileHelper::EHashOptions::None && ErrorMissingHash != None && ErrorMissingHash != EnableVerify;
	}

	// FFileHelper::EEncodingOptions. Inputs: AutoDetect, ForceAnsi, ForceUnicode,
	// ForceUTF8, ForceUTF8WithoutBOM. Oracle: copy equals AutoDetect, assignment to
	// ForceUTF8 replaces, named encodings are distinct.
	bool Observe_Surface004_Nominal()
	{
		FFileHelper::EEncodingOptions AutoDetect = FFileHelper::EEncodingOptions::AutoDetect;
		FFileHelper::EEncodingOptions ForceAnsi = FFileHelper::EEncodingOptions::ForceAnsi;
		FFileHelper::EEncodingOptions ForceUnicode = FFileHelper::EEncodingOptions::ForceUnicode;
		FFileHelper::EEncodingOptions ForceUTF8 = FFileHelper::EEncodingOptions::ForceUTF8;
		FFileHelper::EEncodingOptions ForceUTF8WithoutBOM = FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM;
		FFileHelper::EEncodingOptions Copied = AutoDetect;
		bool bCopyEqualsAutoDetect = Copied == AutoDetect;
		Copied = ForceUTF8;
		return bCopyEqualsAutoDetect && Copied == ForceUTF8 && AutoDetect == FFileHelper::EEncodingOptions::AutoDetect && ForceAnsi != AutoDetect && ForceUnicode != AutoDetect && ForceUTF8WithoutBOM != AutoDetect && ForceUTF8 != ForceUTF8WithoutBOM;
	}

	void ExerciseExpectedFailure()
	{
		FFileHelper::EHashOptions MissingHash = FFileHelper::EHashOptions::ErrorMissingHash;
	}
}
/** @end */

/**
 * @begin f-guid-behavior-01-expected-failure
 * @summary Observe four-word and string FGuid constructors, lexical ordering, and Invalidate. (expected failure path).
 */
// FGuid Guid(const FString& InGuidStr); bool bOrdered = Left < Right;
// void Guid.Invalidate();
// Inputs: Words (1,2,3,4), the default ToString of that GUID, empty string
// construction as the boundary, and a larger GUID for ordering.
// Expected observations: Word constructor stores indexable words. String
// constructor round-trips ToString. Left < Right is true for (1,..) vs
// (5,..). Invalidate clears IsValid.
// Boundary/ownership: Invalid string construction is the diagnostic path.
// Ordering uses the same opCmp surface for <=, >, and >=.

namespace TS_FGuid_Behavior_01
{
	bool Observe_Guid_Nominal()
	{
		FGuid FromWords(1, 2, 3, 4);
		FString Text = FromWords.ToString();
		FGuid FromString(Text);
		return FromWords[0] == 1 && FromWords[3] == 4 && FromString == FromWords;
	}

	bool Observe_Ordering_Nominal()
	{
		FGuid Left(1, 2, 3, 4);
		FGuid Right(5, 6, 7, 8);
		return Left < Right && Left <= Right && Right > Left && Right >= Left;
	}

	bool Observe_Invalidate_Nominal()
	{
		FGuid Guid(1, 2, 3, 4);
		bool bWasValid = Guid.IsValid();
		Guid.Invalidate();
		bool bNowInvalid = !Guid.IsValid();
		Guid.Invalidate();
		bool bRepeatedInvalidateStable = !Guid.IsValid();
		return bWasValid && bNowInvalid && bRepeatedInvalidateStable;
	}

	void ExerciseExpectedFailure()
	{
		FGuid Invalid("not-a-guid");
	}
}
/** @end */

/**
 * @begin f-guid-operators-01-expected-failure
 * @summary Observe GUID equality and indexed word access, including aliasing through the mutable subscript. (expected failure path).
 */
// const uint32& Word = ConstGuid[Index];
// Inputs: Guid(1,2,3,4), an identical copy, a zero Guid(0,0,0,0), and index
// 0 as the first word plus 3 as the last word.
// Expected observations: Identical GUIDs compare true. Zero vs nonzero is
// false. Guid[0] is 1. Assigning through the mutable reference changes word 0
// and is visible on a later read of Guid[0].
// Boundary/ownership: Subscript returns an alias into the GUID words.
// Out-of-range index is the diagnostic path.

namespace TS_FGuid_Operators_01
{
	bool Observe_Equality_Nominal()
	{
		FGuid Left(1, 2, 3, 4);
		FGuid Right(1, 2, 3, 4);
		FGuid Zero(0, 0, 0, 0);
		return Left == Right && !(Left == Zero);
	}

	bool Observe_Index_Nominal()
	{
		FGuid Guid(1, 2, 3, 4);
		uint32 First = Guid[0];
		uint32 Last = Guid[3];
		Guid[0] = 9;
		uint32 Aliased = Guid[0];
		const FGuid ConstGuid(1, 2, 3, 4);
		uint32 ConstWord = ConstGuid[1];
		return First == 1 && Last == 4 && Aliased == 9 && ConstWord == 2;
	}

	void ExerciseExpectedFailure()
	{
		FGuid Guid(1, 2, 3, 4);
		uint32 OutOfRange = Guid[4];
	}
}
/** @end */

/**
 * @begin f-hit-result-behavior-01-expected-failure
 * @summary Observe FHitResult constructors and the first block of contact fields through TraceStart. (expected failure path).
 */
// FHitResult Hit(const FVector& TraceStart, const FVector& TraceEnd);
// int Hit.FaceIndex; uint8 Hit.ElementIndex; int Hit.Item; int Hit.MyItem;
// float32 Hit.PenetrationDepth; float32 Hit.Distance; float32 Hit.Time;
// FVector Hit.TraceStart;
// Inputs: AActor CDO, UBoxComponent CDO, HitLoc (1,2,3), HitNorm (0,0,1),
// TraceStart ZeroVector, TraceEnd (100,0,0), FaceIndex 3, ElementIndex 2,
// Item 7, MyItem 8, PenetrationDepth 1.5, Distance 50, Time 0.5.
// Expected observations: Actor/component constructor stores location and
// normal. Trace constructor stores start/end. Each field round-trips.
// Boundary/ownership: Constructors copy contact data. FaceIndex is the
// triangle index. Null actor/component is the diagnostic companion.

namespace TS_FHitResult_Behavior_01
{
	// FHitResult actor/component and trace-segment constructors.
	// Inputs: Actor CDO, Box CDO, HitLoc (1,2,3), HitNorm (0,0,1), start Zero, end (100,0,0).
	// Oracle: stored handles and vectors match. Null CDO is setup failure.
	bool Observe_Hit_Nominal()
	{
		AActor ActorCdo = TSubclassOf<AActor>(AActor::StaticClass()).GetDefaultObject();
		UBoxComponent BoxCdo = TSubclassOf<UBoxComponent>(UBoxComponent::StaticClass()).GetDefaultObject();
		if (ActorCdo is null)
		{
			throw("TS_FHitResult_Behavior_01 setup: required Actor CDO is null");
		}
		if (BoxCdo is null)
		{
			throw("TS_FHitResult_Behavior_01 setup: required UBoxComponent CDO is null");
		}
		FVector HitLoc(1.0, 2.0, 3.0);
		FVector HitNorm(0.0, 0.0, 1.0);
		FHitResult Contact(ActorCdo, BoxCdo, HitLoc, HitNorm);
		FVector TraceStart = FVector::ZeroVector;
		FVector TraceEnd(100.0, 0.0, 0.0);
		FHitResult Trace(TraceStart, TraceEnd);
		return Contact.GetActor() == ActorCdo && Contact.GetComponent() == BoxCdo && Contact.Location.Equals(HitLoc) && Contact.Normal.Equals(HitNorm) && Trace.TraceStart.Equals(TraceStart) && Trace.TraceEnd.Equals(TraceEnd);
	}

	// FHitResult.FaceIndex. Inputs: default trace hit, assign 3. Oracle: assigned value is 3 and differs from default.
	bool Observe_Surface003_Nominal()
	{
		FHitResult Hit(FVector::ZeroVector, FVector(100.0, 0.0, 0.0));
		int DefaultIndex = Hit.FaceIndex;
		Hit.FaceIndex = 3;
		int Assigned = Hit.FaceIndex;
		return Assigned == 3 && DefaultIndex != 3;
	}

	// FHitResult.ElementIndex. Inputs: default trace hit, assign 2. Oracle: assigned value is 2.
	bool Observe_Surface004_Nominal()
	{
		FHitResult Hit(FVector::ZeroVector, FVector(100.0, 0.0, 0.0));
		Hit.ElementIndex = 2;
		uint8 Assigned = Hit.ElementIndex;
		return Assigned == 2;
	}

	// FHitResult.Item. Inputs: default trace hit, assign 7. Oracle: assigned value is 7.
	bool Observe_Surface005_Nominal()
	{
		FHitResult Hit(FVector::ZeroVector, FVector(100.0, 0.0, 0.0));
		Hit.Item = 7;
		int Assigned = Hit.Item;
		return Assigned == 7;
	}

	// FHitResult.MyItem. Inputs: default trace hit, assign 8. Oracle: assigned value is 8.
	bool Observe_Surface006_Nominal()
	{
		FHitResult Hit(FVector::ZeroVector, FVector(100.0, 0.0, 0.0));
		Hit.MyItem = 8;
		int Assigned = Hit.MyItem;
		return Assigned == 8;
	}

	// FHitResult.PenetrationDepth. Inputs: default trace hit, assign 1.5. Oracle: assigned value is 1.5.
	bool Observe_Surface007_Nominal()
	{
		FHitResult Hit(FVector::ZeroVector, FVector(100.0, 0.0, 0.0));
		Hit.PenetrationDepth = 1.5;
		float32 Assigned = Hit.PenetrationDepth;
		return Assigned == 1.5;
	}

	// FHitResult.Distance. Inputs: default trace hit, assign 50. Oracle: assigned value is 50.
	bool Observe_Surface008_Nominal()
	{
		FHitResult Hit(FVector::ZeroVector, FVector(100.0, 0.0, 0.0));
		Hit.Distance = 50.0;
		float32 Assigned = Hit.Distance;
		return Assigned == 50.0;
	}

	// FHitResult.Time. Inputs: default trace hit, assign 0.5. Oracle: assigned value is 0.5.
	bool Observe_Surface009_Nominal()
	{
		FHitResult Hit(FVector::ZeroVector, FVector(100.0, 0.0, 0.0));
		Hit.Time = 0.5;
		float32 Assigned = Hit.Time;
		return Assigned == 0.5;
	}

	// FHitResult.TraceStart. Inputs: constructor start ZeroVector, assign (5,6,7).
	// Oracle: default equals ZeroVector, assigned equals (5,6,7).
	bool Observe_Surface010_Nominal()
	{
		FHitResult Hit(FVector::ZeroVector, FVector(100.0, 0.0, 0.0));
		FVector DefaultStart = Hit.TraceStart;
		Hit.TraceStart = FVector(5.0, 6.0, 7.0);
		FVector Assigned = Hit.TraceStart;
		return DefaultStart.Equals(FVector::ZeroVector) && Assigned.Equals(FVector(5.0, 6.0, 7.0));
	}

	void ExerciseExpectedFailure()
	{
		AActor NullActor;
		UPrimitiveComponent NullComponent;
		FHitResult Hit(NullActor, NullComponent, FVector::ZeroVector, FVector(0.0, 0.0, 1.0));
	}
}
/** @end */

/**
 * @begin f-instanced-struct-queries-01-expected-failure
 * @summary Observe typed Get/GetMutable aliasing, deprecated copy-out Get, Contains, IsValid, and GetScriptStruct on empty and seeded receivers. (expected failure path).
 */
// FScriptStructWildcard& InstancedStruct.GetMutable(const UScriptStruct StructType);
// void InstancedStruct.Get(?&out Struct) const;
// bool InstancedStruct.Contains(const UScriptStruct StructType) const;
// bool InstancedStruct.IsValid() const;
// UScriptStruct InstancedStruct.GetScriptStruct() const;
// Inputs: Default-empty FInstancedStruct, Make from payload Value=7, the
// payload type as StructType, and a second payload type as the mismatch key.
// Expected observations: Empty IsValid is false and Contains is false.
// Seeded Get returns Value 7. GetMutable write-through is visible on a later
// Get. Deprecated Get copies into the out struct. GetScriptStruct is non-null
// only when valid.
// Boundary/ownership: Get/GetMutable return aliases into instanced storage
// and throw on empty or type mismatch. That throw is the expected-failure
// path. Deprecated Get copies rather than aliasing.

USTRUCT()
struct FTSInstancedStructQueryPayload
{
	UPROPERTY()
	int32 Value = 7;
}

USTRUCT()
struct FTSInstancedStructQueryOtherPayload
{
	UPROPERTY()
	int32 Other = 1;
}

namespace TS_FInstancedStruct_Queries_01
{
	bool Observe_Get_Nominal()
	{
		FTSInstancedStructQueryPayload Payload;
		Payload.Value = 7;
		FInstancedStruct Instanced = FInstancedStruct::Make(Payload);
		const FTSInstancedStructQueryPayload& Got = Instanced.Get(FTSInstancedStructQueryPayload);

		FTSInstancedStructQueryPayload OutCopy;
		OutCopy.Value = -1;
		int32 OutBefore = OutCopy.Value;
		Instanced.Get(OutCopy);
		int32 OutAfter = OutCopy.Value;
		return Got.Value == 7 && OutBefore == -1 && OutAfter == 7;
	}

	bool Observe_GetMutable_Nominal()
	{
		FTSInstancedStructQueryPayload Payload;
		Payload.Value = 7;
		FInstancedStruct Instanced = FInstancedStruct::Make(Payload);
		FTSInstancedStructQueryPayload& Mutable = Instanced.GetMutable(FTSInstancedStructQueryPayload);
		int32 Before = Mutable.Value;
		Mutable.Value = 11;
		const FTSInstancedStructQueryPayload& AfterAlias = Instanced.Get(FTSInstancedStructQueryPayload);
		return Before == 7 && AfterAlias.Value == 11;
	}

	bool Observe_Contains_Nominal()
	{
		FInstancedStruct Empty;
		FTSInstancedStructQueryPayload Payload;
		FInstancedStruct Instanced = FInstancedStruct::Make(Payload);
		UScriptStruct StructType = Instanced.GetScriptStruct();
		FTSInstancedStructQueryOtherPayload Other;
		FInstancedStruct OtherInstanced = FInstancedStruct::Make(Other);
		UScriptStruct OtherType = OtherInstanced.GetScriptStruct();
		return !Empty.Contains(StructType) && Instanced.Contains(StructType) && !Instanced.Contains(OtherType);
	}

	bool Observe_IsValid_Nominal()
	{
		FInstancedStruct Empty;
		FTSInstancedStructQueryPayload Payload;
		FInstancedStruct Instanced = FInstancedStruct::Make(Payload);
		return !Empty.IsValid() && Instanced.IsValid();
	}

	bool Observe_GetScriptStruct_Nominal()
	{
		FInstancedStruct Empty;
		UScriptStruct EmptyType = Empty.GetScriptStruct();
		FTSInstancedStructQueryPayload Payload;
		FInstancedStruct Instanced = FInstancedStruct::Make(Payload);
		UScriptStruct SeededType = Instanced.GetScriptStruct();
		return EmptyType is null && SeededType != nullptr;
	}

	void ExerciseExpectedFailure()
	{
		FTSInstancedStructQueryPayload Payload;
		FInstancedStruct Instanced = FInstancedStruct::Make(Payload);
		const FTSInstancedStructQueryOtherPayload& Mismatch = Instanced.Get(FTSInstancedStructQueryOtherPayload);
	}
}
/** @end */

/**
 * @begin f-int-point-operators-01-expected-failure
 * @summary Observe FIntPoint subscript and equality, including invalid index. (expected failure path).
 */
namespace TS_FIntPoint_Operators_01
{
	bool Observe_Index_Nominal()
	{
		FIntPoint Point(2, 4);
		return Point[0] == 2 && Point[1] == 4;
	}

	bool Observe_Equality_Nominal()
	{
		FIntPoint Point(2, 4);
		FIntPoint Other(2, 4);
		FIntPoint Different(2, 5);
		return (Point == Other) && !(Point == Different);
	}

	void ExerciseExpectedFailure()
	{
		FIntPoint Point(2, 4);
		int32 Invalid = Point[2];
	}
}
/** @end */

/**
 * @begin f-int-vector-operators-01-expected-failure
 * @summary Observe FIntVector value-returning arithmetic, subscript, equality, and string concatenation. (expected failure path).
 */
// Vector[Index]; Vector == Other; Text + Vector;
// Inputs: (2,4,6), Other (1,1,1), Scale 2, Divisor 2, index 0/2, prefix "v:".
// Expected observations: + is (3,5,7). [0] is X. Equality is true for copies.
// Text + Vector is longer than the prefix.
// Boundary/ownership: / uses integer division. Invalid index is diagnostic.

namespace TS_FIntVector_Operators_01
{
	// Vector + Other is (3,5,7). FString + Vector is longer than "v:". Source unchanged.
	bool Observe_Addition_Nominal()
	{
		FIntVector Vector(2, 4, 6);
		FIntVector Sum = Vector + FIntVector(1, 1, 1);
		FString Combined = FString("v:") + Vector;
		return Sum.X == 3 && Sum.Z == 7 && Combined.Len() > 2 && Vector.X == 2;
	}

	// Vector - Other is (1,3,5). Value-returning subtraction.
	bool Observe_Subtraction_Nominal()
	{
		FIntVector Vector(2, 4, 6);
		FIntVector Difference = Vector - FIntVector(1, 1, 1);
		return Difference.X == 1 && Difference.Z == 5;
	}

	// Vector * 2 is (4,8,12). Value-returning scale.
	bool Observe_Surface013_Nominal()
	{
		FIntVector Vector(2, 4, 6);
		FIntVector Scaled = Vector * 2;
		return Scaled.X == 4 && Scaled.Z == 12;
	}

	// Vector / 2 is (1,2,3) with integer division.
	bool Observe_Surface014_Nominal()
	{
		FIntVector Vector(2, 4, 6);
		FIntVector Quotient = Vector / 2;
		return Quotient.Y == 2 && Quotient.Z == 3;
	}

	// Vector[0] is X and Vector[2] is Z. Subscript query.
	bool Observe_Index_Nominal()
	{
		FIntVector Vector(2, 4, 6);
		return Vector[0] == 2 && Vector[2] == 6;
	}

	// Copies compare true; differing Z compares false. Exact equality.
	bool Observe_Equality_Nominal()
	{
		FIntVector Left(2, 4, 6);
		FIntVector Right(2, 4, 6);
		FIntVector Different(2, 4, 7);
		return (Left == Right) && !(Left == Different);
	}

	void ExerciseExpectedFailure()
	{
		FIntVector Vector(2, 4, 6);
		int32 Invalid = Vector[3];
	}
}
/** @end */

/**
 * @begin f-int-vector2-operators-01-expected-failure
 * @summary Observe FIntVector2 const subscript and equality. (expected failure path).
 */
// bool bEqual = Left == Right;
// Inputs: (2,4), index 0/1, identical copy, different Y, invalid index 2.
// Expected observations: [0] is X. Copies compare true.
// Boundary/ownership: Subscript returns a const alias. Out-of-range is
// diagnostic.

namespace TS_FIntVector2_Operators_01
{
	bool Observe_Index_Nominal()
	{
		FIntVector2 Vector(2, 4);
		return Vector[0] == 2 && Vector[1] == 4;
	}

	bool Observe_Equality_Nominal()
	{
		FIntVector2 Left(2, 4);
		FIntVector2 Right(2, 4);
		FIntVector2 Different(2, 5);
		return (Left == Right) && !(Left == Different);
	}

	void ExerciseExpectedFailure()
	{
		FIntVector2 Vector(2, 4);
		int32 Invalid = Vector[2];
	}
}
/** @end */

/**
 * @begin f-int-vector4-operators-01-expected-failure
 * @summary Observe FIntVector4 const subscript and equality. (expected failure path).
 */
// bool bEqual = Left == Right;
// Inputs: (2,4,6,8), index 0 and 3, identical copy, different W, invalid 4.
// Expected observations: [0] is X, [3] is W. Copies compare true.
// Boundary/ownership: Out-of-range index is the diagnostic path.

namespace TS_FIntVector4_Operators_01
{
	bool Observe_Index_Nominal()
	{
		FIntVector4 Vector(2, 4, 6, 8);
		return Vector[0] == 2 && Vector[3] == 8;
	}

	bool Observe_Equality_Nominal()
	{
		FIntVector4 Left(2, 4, 6, 8);
		FIntVector4 Right(2, 4, 6, 8);
		FIntVector4 Different(2, 4, 6, 9);
		return (Left == Right) && !(Left == Different);
	}

	void ExerciseExpectedFailure()
	{
		FIntVector4 Vector(2, 4, 6, 8);
		int32 Invalid = Vector[4];
	}
}
/** @end */

/**
 * @begin f-math-namespace-and-global-functions-01-expected-failure
 * @summary Observe Math random helpers, unit-vector cones, circle samples, and the pulsating scalar, plus the degenerate cone-axis diagnostic. (expected failure path).
 */
// Math::VRand; Math::VRandCone; Math::RandPointInCircle;
// Math::MakePulsatingValue.
// Inputs: RandHelper max 10 and nonpositive 0/-5; RandRange [1,5] int and
// float; VRandCone axis (0,0,1) with half-angle PI/4 and the two-arg cone;
// circle radius 4; pulse time 0.25 at 1 Hz with omitted and explicit phase;
// zero DDir as the diagnostic companion.
// Expected observations: RandHelper is in [0, Max) and nonpositive Max
// returns 0. RandRange stays in [Min, Max]. VRand and VRandCone are unit
// length. Circle samples stay within Radius. Pulse is in [0, 1].
// Boundary/ownership: Results are random; observe range/unit-length/boolean,
// not exact values. DDir is expected to be normalized. Call Math::.

namespace TS_FMath_NamespaceAndGlobalFunctions_01
{
	bool Observe_RandHelper_Nominal()
	{
		int32 InRange = Math::RandHelper(10);
		int32 InRangeAgain = Math::RandHelper(10);
		int32 ZeroMax = Math::RandHelper(0);
		int32 NegativeMax = Math::RandHelper(-5);
		return InRange >= 0 && InRange < 10 &&
			InRangeAgain >= 0 && InRangeAgain < 10 &&
			ZeroMax == 0 &&
			NegativeMax == 0;
	}

	bool Observe_RandRange_Nominal()
	{
		int32 IntSample = Math::RandRange(1, 5);
		int32 IntEqual = Math::RandRange(3, 3);
		float64 Min64 = 1.0;
		float64 Max64 = 5.0;
		float64 Float64Sample = Math::RandRange(Min64, Max64);
		float32 Min32 = 1.0;
		float32 Max32 = 5.0;
		float32 Float32Sample = Math::RandRange(Min32, Max32);
		return IntSample >= 1 && IntSample <= 5 &&
			IntEqual == 3 &&
			Float64Sample >= 1.0 && Float64Sample <= 5.0 &&
			Float32Sample >= 1.0 && Float32Sample <= 5.0;
	}

	bool Observe_RandBool_Nominal()
	{
		int32 TrueCount = 0;
		if (Math::RandBool())
		{
			TrueCount += 1;
		}
		if (Math::RandBool())
		{
			TrueCount += 1;
		}
		if (Math::RandBool())
		{
			TrueCount += 1;
		}
		return TrueCount >= 0 && TrueCount <= 3;
	}

	bool Observe_VRand_Nominal()
	{
		FVector Unit = Math::VRand();
		FVector UnitAgain = Math::VRand();
		return Unit.IsNormalized() && UnitAgain.IsNormalized();
	}

	bool Observe_VRandCone_Nominal()
	{
		FVector Axis(0.0, 0.0, 1.0);
		float32 Horizontal = float32(HALF_PI * 0.5);
		float32 Vertical = float32(HALF_PI * 0.5);
		FVector Anisotropic = Math::VRandCone(Axis, Horizontal, Vertical);
		float32 HalfAngle = float32(HALF_PI);
		FVector Isotropic = Math::VRandCone(Axis, HalfAngle);
		float64 AnisotropicDot = Anisotropic.DotProduct(Axis);
		float64 IsotropicDot = Isotropic.DotProduct(Axis);
		return Anisotropic.IsNormalized() &&
			AnisotropicDot >= 0.0 &&
			Isotropic.IsNormalized() &&
			IsotropicDot >= -KINDA_SMALL_NUMBER;
	}

	bool Observe_RandPointInCircle_Nominal()
	{
		float32 Radius = 4.0;
		FVector2D Inside = Math::RandPointInCircle(Radius);
		FVector2D InsideAgain = Math::RandPointInCircle(Radius);
		float32 ZeroRadius = 0.0;
		FVector2D Origin = Math::RandPointInCircle(ZeroRadius);
		return Inside.Size() <= 4.0 + KINDA_SMALL_NUMBER &&
			InsideAgain.Size() <= 4.0 + KINDA_SMALL_NUMBER &&
			Origin.Size() <= KINDA_SMALL_NUMBER;
	}

	bool Observe_MakePulsatingValue_Nominal()
	{
		float64 Time = 0.25;
		float32 Pulses = 1.0;
		float32 PulseDefault = Math::MakePulsatingValue(Time, Pulses);
		float32 Phase = 0.5;
		float32 PulsePhased = Math::MakePulsatingValue(Time, Pulses, Phase);
		float32 PulseZeroTime = Math::MakePulsatingValue(0.0, Pulses);
		return PulseDefault >= 0.0 && PulseDefault <= 1.0 &&
			PulsePhased >= 0.0 && PulsePhased <= 1.0 &&
			PulseZeroTime >= 0.0 && PulseZeroTime <= 1.0;
	}

	void ExerciseExpectedFailure()
	{
		FVector ZeroAxis;
		float32 HalfAngle = float32(HALF_PI * 0.25);
		FVector Degenerate = Math::VRandCone(ZeroAxis, HalfAngle);
	}
}
/** @end */

/**
 * @begin f-math-namespace-and-global-functions-21-expected-failure
 * @summary Observe remaining FVector easings, NormalizeToRange, and IntegerDivisionTrunc including divide-by-zero. (expected failure path).
 */
// Math::CircularOut; Math::CircularInOut; Math::NormalizeToRange;
// Math::IntegerDivisionTrunc.
// Inputs: FVector (0,0,0) to (10,0,0) at alpha 0/0.5/1; NormalizeToRange
// 5 and 15 over [0,10]; IntegerDivisionTrunc 7/3, -7/3, and unsigned 10/3;
// DivideBy 0 as the diagnostic companion.
// Expected observations: Vector endpoints match A and B. NormalizeToRange(5)
// is 0.5 and 15 is unclamped 1.5. 7/3 truncates to 2; -7/3 truncates toward
// zero to -2.
// Boundary/ownership: DivideBy must be nonzero; zero throws. Overflow of
// MIN integer is also rejected. Call Math::, never FMath::.

namespace TS_FMath_NamespaceAndGlobalFunctions_21
{
	bool Observe_ExpoOut_Nominal()
	{
		FVector A(0.0, 0.0, 0.0);
		FVector B(10.0, 0.0, 0.0);
		float32 Zero = 0.0;
		float32 Half = 0.5;
		float32 One = 1.0;
		FVector Start = Math::ExpoOut(A, B, Zero);
		FVector Mid = Math::ExpoOut(A, B, Half);
		FVector End = Math::ExpoOut(A, B, One);
		return Start.Equals(A) && Mid.X > 0.0 && Mid.X < 10.0 && End.Equals(B);
	}

	bool Observe_ExpoInOut_Nominal()
	{
		FVector A(0.0, 0.0, 0.0);
		FVector B(10.0, 0.0, 0.0);
		float32 Zero = 0.0;
		float32 Half = 0.5;
		float32 One = 1.0;
		FVector Start = Math::ExpoInOut(A, B, Zero);
		FVector Mid = Math::ExpoInOut(A, B, Half);
		FVector End = Math::ExpoInOut(A, B, One);
		return Start.Equals(A) && Mid.X > 0.0 && Mid.X < 10.0 && End.Equals(B);
	}

	bool Observe_CircularIn_Nominal()
	{
		FVector A(0.0, 0.0, 0.0);
		FVector B(10.0, 0.0, 0.0);
		float32 Zero = 0.0;
		float32 Half = 0.5;
		float32 One = 1.0;
		FVector Start = Math::CircularIn(A, B, Zero);
		FVector Mid = Math::CircularIn(A, B, Half);
		FVector End = Math::CircularIn(A, B, One);
		return Start.Equals(A) && Mid.X > 0.0 && Mid.X < 10.0 && End.Equals(B);
	}

	bool Observe_CircularOut_Nominal()
	{
		FVector A(0.0, 0.0, 0.0);
		FVector B(10.0, 0.0, 0.0);
		float32 Zero = 0.0;
		float32 Half = 0.5;
		float32 One = 1.0;
		FVector Start = Math::CircularOut(A, B, Zero);
		FVector Mid = Math::CircularOut(A, B, Half);
		FVector End = Math::CircularOut(A, B, One);
		return Start.Equals(A) && Mid.X > 0.0 && Mid.X < 10.0 && End.Equals(B);
	}

	bool Observe_CircularInOut_Nominal()
	{
		FVector A(0.0, 0.0, 0.0);
		FVector B(10.0, 0.0, 0.0);
		float32 Zero = 0.0;
		float32 Half = 0.5;
		float32 One = 1.0;
		FVector Start = Math::CircularInOut(A, B, Zero);
		FVector Mid = Math::CircularInOut(A, B, Half);
		FVector End = Math::CircularInOut(A, B, One);
		return Start.Equals(A) && Math::IsNearlyEqual(Mid.X, 5.0, KINDA_SMALL_NUMBER) && End.Equals(B);
	}

	bool Observe_NormalizeToRange_Nominal()
	{
		float64 Mid = Math::NormalizeToRange(5.0, 0.0, 10.0);
		float64 Low = Math::NormalizeToRange(0.0, 0.0, 10.0);
		float64 High = Math::NormalizeToRange(15.0, 0.0, 10.0);
		float64 Degenerate = Math::NormalizeToRange(5.0, 3.0, 3.0);
		return Math::IsNearlyEqual(Mid, 0.5) && Math::IsNearlyEqual(Low, 0.0) && Math::IsNearlyEqual(High, 1.5) && Math::IsFinite(Degenerate);
	}

	bool Observe_IntegerDivisionTrunc_Nominal()
	{
		int32 Pos32 = Math::IntegerDivisionTrunc(7, 3);
		int32 Neg32 = Math::IntegerDivisionTrunc(-7, 3);
		int32 Exact32 = Math::IntegerDivisionTrunc(9, 3);
		int64 Pos64 = Math::IntegerDivisionTrunc(int64(7), int64(3));
		int64 Neg64 = Math::IntegerDivisionTrunc(int64(-7), int64(3));
		uint32 PosU32 = Math::IntegerDivisionTrunc(uint32(10), uint32(3));
		uint64 PosU64 = Math::IntegerDivisionTrunc(uint64(10), uint64(3));
		return Pos32 == 2 && Neg32 == -2 && Exact32 == 3 && Pos64 == 2 && Neg64 == int64(-2) && PosU32 == 3 && PosU64 == uint64(3);
	}

	void ExerciseExpectedFailure()
	{
		Math::IntegerDivisionTrunc(1, 0);
	}
}
/** @end */

/**
 * @begin f-math-queries-01-expected-failure
 * @summary Observe Math reflection, nearly-equal/zero, power-of-two, and shortest signed angle-delta queries. (expected failure path).
 */
// Math::IsNearlyZero; Math::IsPowerOfTwo; Math::FindDeltaAngleDegrees;
// Math::FindDeltaAngleRadians.
// Inputs: Direction (1,0,0) with unit normal (-1,0,0); 1 vs 1 and 1 vs 2;
// 0 and SMALL_NUMBER/2; 8/7/0/1; 0-to-90 degrees and 0-to-HALF_PI radians;
// a zero SurfaceNormal as the diagnostic companion.
// Expected observations: Reflection X is -1. Equal pairs are true; 1 vs 2 is
// false. Zero is nearly zero; 1 is not. 8 and 1 are powers of two; 7 and 0
// are not. 0-to-90 delta is 90 degrees.
// Boundary/ownership: Call Math::, never FMath::. ErrorTolerance defaults to
// SMALL_NUMBER. Zero SurfaceNormal is a degenerate reflection.

namespace TS_FMath_Queries_01
{
	bool Observe_GetReflectionVector_Nominal()
	{
		FVector Direction(1.0, 0.0, 0.0);
		FVector SurfaceNormal(-1.0, 0.0, 0.0);
		FVector Reflected = Math::GetReflectionVector(Direction, SurfaceNormal);
		return Reflected.X == -1.0 && Reflected.Y == 0.0 && Reflected.Z == 0.0;
	}

	bool Observe_IsNearlyEqual_Nominal()
	{
		float64 Left64 = 1.0;
		float64 Right64 = 1.0;
		bool bEqual64Default = Math::IsNearlyEqual(Left64, Right64);
		bool bEqual64Explicit = Math::IsNearlyEqual(Left64, Right64, SMALL_NUMBER);
		bool bUnequal64 = Math::IsNearlyEqual(Left64, 2.0);
		float64 Near64 = 1.0 + SMALL_NUMBER * 0.5;
		bool bTolerant64 = Math::IsNearlyEqual(Left64, Near64);

		float32 Left32 = 1.0;
		float32 Right32 = 1.0;
		float32 Two32 = 2.0;
		float32 Tolerance32 = float32(SMALL_NUMBER);
		bool bEqual32Default = Math::IsNearlyEqual(Left32, Right32);
		bool bEqual32Explicit = Math::IsNearlyEqual(Left32, Right32, Tolerance32);
		bool bUnequal32 = Math::IsNearlyEqual(Left32, Two32);
		return bEqual64Default && bEqual64Explicit && !bUnequal64 && bTolerant64 && bEqual32Default && bEqual32Explicit && !bUnequal32;
	}

	bool Observe_IsNearlyZero_Nominal()
	{
		float64 Zero64 = 0.0;
		bool bZero64Default = Math::IsNearlyZero(Zero64);
		bool bZero64Explicit = Math::IsNearlyZero(Zero64, SMALL_NUMBER);
		bool bOne64 = Math::IsNearlyZero(1.0);
		float64 Tiny64 = SMALL_NUMBER * 0.5;
		bool bTiny64 = Math::IsNearlyZero(Tiny64);

		float32 Zero32 = 0.0;
		float32 One32 = 1.0;
		float32 Tolerance32 = float32(SMALL_NUMBER);
		bool bZero32Default = Math::IsNearlyZero(Zero32);
		bool bZero32Explicit = Math::IsNearlyZero(Zero32, Tolerance32);
		bool bOne32 = Math::IsNearlyZero(One32);
		return bZero64Default && bZero64Explicit && !bOne64 && bTiny64 && bZero32Default && bZero32Explicit && !bOne32;
	}

	bool Observe_IsPowerOfTwo_Nominal()
	{
		bool bEight = Math::IsPowerOfTwo(8);
		bool bSeven = Math::IsPowerOfTwo(7);
		bool bZero = Math::IsPowerOfTwo(0);
		bool bOne = Math::IsPowerOfTwo(1);
		bool bNegative = Math::IsPowerOfTwo(-8);
		return bEight && !bSeven && !bZero && bOne && !bNegative;
	}

	bool Observe_FindDeltaAngleDegrees_Nominal()
	{
		float64 Delta90_64 = Math::FindDeltaAngleDegrees(0.0, 90.0);
		float64 DeltaWrap64 = Math::FindDeltaAngleDegrees(10.0, 350.0);
		bool bDegrees64 = Math::IsNearlyEqual(Delta90_64, 90.0) && Math::IsNearlyEqual(DeltaWrap64, -20.0);

		float32 Start32 = 0.0;
		float32 Target32 = 90.0;
		float32 Delta90_32 = Math::FindDeltaAngleDegrees(Start32, Target32);
		float32 WrapStart32 = 10.0;
		float32 WrapTarget32 = 350.0;
		float32 DeltaWrap32 = Math::FindDeltaAngleDegrees(WrapStart32, WrapTarget32);
		bool bDegrees32 = Math::IsNearlyEqual(Delta90_32, float32(90.0)) && Math::IsNearlyEqual(DeltaWrap32, float32(-20.0));
		return bDegrees64 && bDegrees32;
	}

	bool Observe_FindDeltaAngleRadians_Nominal()
	{
		float64 DeltaHalfPi64 = Math::FindDeltaAngleRadians(0.0, HALF_PI);
		bool bRadians64 = Math::IsNearlyEqual(DeltaHalfPi64, HALF_PI);

		float32 Zero32 = 0.0;
		float32 HalfPi32 = float32(HALF_PI);
		float32 DeltaHalfPi32 = Math::FindDeltaAngleRadians(Zero32, HalfPi32);
		bool bRadians32 = Math::IsNearlyEqual(DeltaHalfPi32, HalfPi32);
		return bRadians64 && bRadians32;
	}

	void ExerciseExpectedFailure()
	{
		FVector Direction(1.0, 0.0, 0.0);
		FVector ZeroNormal;
		Math::GetReflectionVector(Direction, ZeroNormal);
	}
}
/** @end */

/**
 * @begin f-math-queries-04-expected-failure
 * @summary Observe Math range mapping, axis-aligned and oriented box containment, and nearest points on two segments. (expected failure path).
 */
// Math::GetMappedRangeValueUnclamped; Math::IsPointInBox;
// Math::IsPointInBoxWithTransform; Math::FindNearestPointsOnLineSegments.
// Inputs: Input [0,10] to output [0,100]; values 5, 15, -5; origin-zero box
// extent (1,1,1); Identity transform; segments (0,0,0)-(10,0,0) and
// (5,5,0)-(5,10,0); zero BoxExtent as the diagnostic companion.
// Expected observations: 5 maps to 50. Clamped 15 maps to 100; unclamped 15
// maps to 150. Origin is inside the box; (2,0,0) is outside. Nearest points
// are (5,0,0) and (5,5,0).
// Boundary/ownership: Segment out-params are writebacks. Call Math::, never
// FMath::. BoxExtent is a positive half-size. Identity is a local FTransform.

namespace TS_FMath_Queries_04
{
	bool Observe_GetMappedRangeValueClamped_Nominal()
	{
		FVector2D Input64(0.0, 10.0);
		FVector2D Output64(0.0, 100.0);
		float64 Mid64 = Math::GetMappedRangeValueClamped(Input64, Output64, 5.0);
		float64 High64 = Math::GetMappedRangeValueClamped(Input64, Output64, 15.0);
		float64 Low64 = Math::GetMappedRangeValueClamped(Input64, Output64, -5.0);

		FVector2f Input32(0.0, 10.0);
		FVector2f Output32(0.0, 100.0);
		float32 Five32 = 5.0;
		float32 Fifteen32 = 15.0;
		float32 Mid32 = Math::GetMappedRangeValueClamped(Input32, Output32, Five32);
		float32 High32 = Math::GetMappedRangeValueClamped(Input32, Output32, Fifteen32);
		return Mid64 == 50.0 && High64 == 100.0 && Low64 == 0.0 && Mid32 == 50.0 && High32 == 100.0;
	}

	bool Observe_GetMappedRangeValueUnclamped_Nominal()
	{
		FVector2D Input64(0.0, 10.0);
		FVector2D Output64(0.0, 100.0);
		float64 Mid64 = Math::GetMappedRangeValueUnclamped(Input64, Output64, 5.0);
		float64 High64 = Math::GetMappedRangeValueUnclamped(Input64, Output64, 15.0);
		float64 Low64 = Math::GetMappedRangeValueUnclamped(Input64, Output64, -5.0);

		FVector2f Input32(0.0, 10.0);
		FVector2f Output32(0.0, 100.0);
		float32 Five32 = 5.0;
		float32 Fifteen32 = 15.0;
		float32 Mid32 = Math::GetMappedRangeValueUnclamped(Input32, Output32, Five32);
		float32 High32 = Math::GetMappedRangeValueUnclamped(Input32, Output32, Fifteen32);
		return Mid64 == 50.0 && High64 == 150.0 && Low64 == -50.0 && Mid32 == 50.0 && High32 == 150.0;
	}

	bool Observe_IsPointInBox_Nominal()
	{
		FVector Origin;
		FVector Extent(1.0, 1.0, 1.0);
		bool bInside = Math::IsPointInBox(FVector(0.0, 0.0, 0.0), Origin, Extent);
		bool bOnFace = Math::IsPointInBox(FVector(1.0, 0.0, 0.0), Origin, Extent);
		bool bOutside = Math::IsPointInBox(FVector(2.0, 0.0, 0.0), Origin, Extent);
		return bInside && bOnFace && !bOutside;
	}

	bool Observe_IsPointInBoxWithTransform_Nominal()
	{
		FTransform BoxWorldTransform = FTransform::Identity;
		FVector BoxExtent(1.0, 1.0, 1.0);
		bool bInside = Math::IsPointInBoxWithTransform(FVector(0.0, 0.0, 0.0), BoxWorldTransform, BoxExtent);
		bool bOnFace = Math::IsPointInBoxWithTransform(FVector(1.0, 0.0, 0.0), BoxWorldTransform, BoxExtent);
		bool bOutside = Math::IsPointInBoxWithTransform(FVector(2.0, 0.0, 0.0), BoxWorldTransform, BoxExtent);
		return bInside && bOnFace && !bOutside;
	}

	bool Observe_FindNearestPointsOnLineSegments_Nominal()
	{
		FVector Segment1Point;
		FVector Segment2Point;
		Math::FindNearestPointsOnLineSegments(
			FVector(0.0, 0.0, 0.0),
			FVector(10.0, 0.0, 0.0),
			FVector(5.0, 5.0, 0.0),
			FVector(5.0, 10.0, 0.0),
			Segment1Point,
			Segment2Point);
		bool bSegment1 = Segment1Point.Equals(FVector(5.0, 0.0, 0.0), 0.001);
		bool bSegment2 = Segment2Point.Equals(FVector(5.0, 5.0, 0.0), 0.001);
		return bSegment1 && bSegment2;
	}

	void ExerciseExpectedFailure()
	{
		FTransform BoxWorldTransform = FTransform::Identity;
		FVector ZeroExtent;
		Math::IsPointInBoxWithTransform(FVector(1.0, 0.0, 0.0), BoxWorldTransform, ZeroExtent);
	}
}
/** @end */

/**
 * @begin f-overlap-result-behavior-01-expected-failure
 * @summary Observe FOverlapResult.ItemIndex as the overlapped item or body index supplied by a collision query. (expected failure path).
 */
// as the diagnostic path.
// Expected observations: Default ItemIndex is 0. Assigning 3 is visible on a
// later read. The field is an int value, not a live geometry handle.
// Boundary/ownership: ItemIndex does not keep the overlapping body alive.
// Indexing an empty array with that value is the expected-failure path.

namespace TS_FOverlapResult_Behavior_01
{
	// int FOverlapResult.ItemIndex defaults to 0, write 3 is visible, copy keeps 3.
	bool Observe_Surface001_Nominal()
	{
		FOverlapResult Overlap;
		int DefaultIndex = Overlap.ItemIndex;
		Overlap.ItemIndex = 3;
		int WrittenIndex = Overlap.ItemIndex;
		FOverlapResult Copied = Overlap;
		return DefaultIndex == 0 && WrittenIndex == 3 && Copied.ItemIndex == 3;
	}

	void ExerciseExpectedFailure()
	{
		FOverlapResult Overlap;
		TArray<int> EmptyBodies;
		int MissingBody = EmptyBodies[Overlap.ItemIndex];
	}
}
/** @end */

/**
 * @begin f-platform-process-namespace-and-global-functions-01-expected-failure
 * @summary Observe platform directory and executable identity helpers plus LaunchURL overloads. Directory helpers are DefaultSafe. LaunchURL is SubprocessOnly and is not default-executable. (expected failure path).
 */
// FString Path = FPlatformProcess::UserSettingsDir();
// FString Path = FPlatformProcess::UserTempDir();
// FString Path = FPlatformProcess::ApplicationSettingsDir();
// FString Path = FPlatformProcess::ExecutablePath();
// FString Name = FPlatformProcess::ExecutableName();
// FString Path = FPlatformProcess::CurrentWorkingDirectory();
// FPlatformProcess::LaunchURL(const FString& URL, const FString& Params = FString());
// FPlatformProcess::LaunchURL(const FString& URL, const FString& Params, FString& OutError);
// FString Name = FPlatformProcess::ComputerName();
// Inputs: Live process directories. LaunchURL requires bAllowLaunch=true.
// Empty URL/Params as the default launch arguments; invalid URL for OutError.
// Expected observations: Directory and identity helpers return non-empty
// strings. LaunchURL with empty URL returns. OutError is written on the
// diagnostic path.
// Boundary/ownership: Directory helpers return new FStrings. LaunchURL
// borrows URL/Params. OutError is written in place. Missing allow-flag is
// setup failure.

namespace TS_FPlatformProcess_NamespaceAndGlobalFunctions_01
{
	bool Observe_UserDir_Nominal()
	{
		return FPlatformProcess::UserDir().Len() > 0;
	}

	bool Observe_UserSettingsDir_Nominal()
	{
		return FPlatformProcess::UserSettingsDir().Len() > 0;
	}

	bool Observe_UserTempDir_Nominal()
	{
		return FPlatformProcess::UserTempDir().Len() > 0;
	}

	bool Observe_ApplicationSettingsDir_Nominal()
	{
		return FPlatformProcess::ApplicationSettingsDir().Len() > 0;
	}

	bool Observe_ExecutablePath_Nominal()
	{
		return FPlatformProcess::ExecutablePath().Len() > 0;
	}

	bool Observe_ExecutableName_Nominal()
	{
		return FPlatformProcess::ExecutableName().Len() > 0;
	}

	bool Observe_CurrentWorkingDirectory_Nominal()
	{
		return FPlatformProcess::CurrentWorkingDirectory().Len() > 0;
	}

	bool Observe_LaunchURL_Nominal(bool bAllowLaunch)
	{
		if (!bAllowLaunch)
		{
			throw("TS_FPlatformProcess_NamespaceAndGlobalFunctions_01 setup: LaunchURL requires SubprocessOnly host");
		}
		FString EmptyUrl;
		FString EmptyParams;
		FPlatformProcess::LaunchURL(EmptyUrl);
		FPlatformProcess::LaunchURL(EmptyUrl, EmptyParams);
		FString OutError = "Sentinel";
		FPlatformProcess::LaunchURL(EmptyUrl, EmptyParams, OutError);
		return OutError != "Sentinel";
	}

	bool Observe_ComputerName_Nominal()
	{
		return FPlatformProcess::ComputerName().Len() > 0;
	}

	void ExerciseExpectedFailure()
	{
		FString OutError;
		FPlatformProcess::LaunchURL("not-a-protocol://invalid", "", OutError);
	}
}
/** @end */

/**
 * @begin f-quat-namespace-and-global-functions-01-expected-failure
 * @summary Observe FQuat::Identity, Euler/rotator factories, lerp/slerp, and rotational error, with a zero-length slerp as the diagnostic companion. (expected failure path).
 */
// FQuat FQuat::MakeFromEuler(const FVector& Euler);
// FQuat FQuat::MakeFromRotator(const FRotator& Rotator);
// FQuat FQuat::FastLerp(const FQuat& A, const FQuat& B, const float64 Alpha);
// FQuat FQuat::FastBilerp(const FQuat& P00, const FQuat& P10, const FQuat& P01, const FQuat& P11, float64 FracX, float64 FracY);
// FQuat FQuat::Slerp_NotNormalized(const FQuat& Quat1, const FQuat& Quat2, float64 Slerp);
// FQuat FQuat::Slerp(const FQuat& Quat1, const FQuat& Quat2, float64 Slerp);
// float64 FQuat::Error(const FQuat& Q1, const FQuat& Q2);
// float64 FQuat::ErrorAutoNormalize(const FQuat& A, const FQuat& B);
// FQuat FQuat::SlerpFullPath_NotNormalized(const FQuat& Quat1, const FQuat& Quat2, float64 Slerp);
// Inputs: Identity, Euler (0,0,90), Rotator (0,90,0), Alpha/Slerp 0/0.5/1,
// FastBilerp all-identity corners, and a zero quaternion on the failure path.
// Expected observations: Identity is (0,0,0,1). Euler/rotator yaw turns
// Forward toward +Y. Lerp/Slerp at 0 and 1 match the endpoints. Error of
// Identity vs itself is 0; vs yaw is positive.
// Boundary/ownership: Identity is a shared constant. Interpolation returns
// new values. Zero-length Slerp is the diagnostic companion.

namespace TS_FQuat_NamespaceAndGlobalFunctions_01
{
	// FQuat::Identity is the shared (0,0,0,1) constant. Oracle: exact components. Not owned by the caller.
	bool Observe_Surface043_Nominal()
	{
		FQuat Identity = FQuat::Identity;
		return Identity.X == 0.0 && Identity.Y == 0.0 && Identity.Z == 0.0 && Identity.W == 1.0;
	}

	// MakeFromEuler(0,0,90) is yaw 90. Oracle: rotated Forward.Y > 0.9. Returns a new quaternion.
	bool Observe_MakeFromEuler_Nominal()
	{
		FQuat Yaw = FQuat::MakeFromEuler(FVector(0, 0, 90));
		FVector Rotated = Yaw.RotateVector(FVector::ForwardVector);
		return Rotated.Y > 0.9;
	}

	// MakeFromRotator(0,90,0) is yaw 90. Oracle: rotated Forward.Y > 0.9. Returns a new quaternion.
	bool Observe_MakeFromRotator_Nominal()
	{
		FQuat Yaw = FQuat::MakeFromRotator(FRotator(0, 90, 0));
		FVector Rotated = Yaw.RotateVector(FVector::ForwardVector);
		return Rotated.Y > 0.9;
	}

	// FastLerp at 0/1 matches endpoints; mid has non-zero size. Inputs: Identity and yaw 90. New values.
	bool Observe_FastLerp_Nominal()
	{
		FQuat From = FQuat::Identity;
		FQuat To = FQuat(FRotator(0, 90, 0));
		FQuat Start = FQuat::FastLerp(From, To, 0.0);
		FQuat End = FQuat::FastLerp(From, To, 1.0);
		FQuat Mid = FQuat::FastLerp(From, To, 0.5);
		return Start.Equals(From) && End.Equals(To) && Mid.Size() > 0.0;
	}

	// FastBilerp of all-identity corners is identity at (0,0) and non-zero at (0.5,0.5). New values.
	bool Observe_FastBilerp_Nominal()
	{
		FQuat Identity = FQuat::Identity;
		FQuat Result = FQuat::FastBilerp(Identity, Identity, Identity, Identity, 0.5, 0.5);
		FQuat Corner = FQuat::FastBilerp(Identity, Identity, Identity, Identity, 0.0, 0.0);
		return Result.Size() > 0.0 && Corner.Equals(Identity);
	}

	// Slerp_NotNormalized at 0/1 matches endpoints. Inputs: Identity and yaw 90. New values.
	bool Observe_Slerp_NotNormalized_Nominal()
	{
		FQuat From = FQuat::Identity;
		FQuat To = FQuat(FRotator(0, 90, 0));
		FQuat Start = FQuat::Slerp_NotNormalized(From, To, 0.0);
		FQuat End = FQuat::Slerp_NotNormalized(From, To, 1.0);
		return Start.Equals(From) && End.Equals(To);
	}

	// Slerp at 0/1 matches endpoints; mid is normalized. Inputs: Identity and yaw 90. New values.
	bool Observe_Slerp_Nominal()
	{
		FQuat From = FQuat::Identity;
		FQuat To = FQuat(FRotator(0, 90, 0));
		FQuat Start = FQuat::Slerp(From, To, 0.0);
		FQuat End = FQuat::Slerp(From, To, 1.0);
		FQuat Mid = FQuat::Slerp(From, To, 0.5);
		return Start.Equals(From) && End.Equals(To) && Mid.IsNormalized();
	}

	// Error of Identity vs itself is 0; vs yaw 90 is positive. Does not mutate inputs.
	bool Observe_Error_Nominal()
	{
		float64 Same = FQuat::Error(FQuat::Identity, FQuat::Identity);
		float64 Different = FQuat::Error(FQuat::Identity, FQuat(FRotator(0, 90, 0)));
		return Same == 0.0 && Different > 0.0;
	}

	// ErrorAutoNormalize treats (0,0,0,2) as Identity; yaw 90 remains positive. Does not mutate inputs.
	bool Observe_ErrorAutoNormalize_Nominal()
	{
		FQuat Doubled(0.0, 0.0, 0.0, 2.0);
		float64 Same = FQuat::ErrorAutoNormalize(Doubled, FQuat::Identity);
		float64 Different = FQuat::ErrorAutoNormalize(FQuat::Identity, FQuat(FRotator(0, 90, 0)));
		return Same == 0.0 && Different > 0.0;
	}

	// SlerpFullPath_NotNormalized at 0/1 matches endpoints. Inputs: Identity and yaw 90. New values.
	bool Observe_SlerpFullPath_NotNormalized_Nominal()
	{
		FQuat From = FQuat::Identity;
		FQuat To = FQuat(FRotator(0, 90, 0));
		FQuat Start = FQuat::SlerpFullPath_NotNormalized(From, To, 0.0);
		FQuat End = FQuat::SlerpFullPath_NotNormalized(From, To, 1.0);
		return Start.Equals(From) && End.Equals(To);
	}

	void ExerciseExpectedFailure()
	{
		FQuat Zero(0.0, 0.0, 0.0, 0.0);
		FQuat Result = FQuat::Slerp(Zero, Zero, 0.5);
	}
}
/** @end */

/**
 * @begin f-quat4f-namespace-and-global-functions-01-expected-failure
 * @summary Observe FQuat4f::Identity, Euler factory, lerp/slerp, error, and full-path slerp, with a zero-length slerp as the diagnostic companion. (expected failure path).
 */
// FQuat4f FQuat4f::MakeFromEuler(const FVector3f& Euler);
// FQuat4f FQuat4f::FastLerp(const FQuat4f& A, const FQuat4f& B, const float32 Alpha);
// FQuat4f FQuat4f::FastBilerp(const FQuat4f& P00, const FQuat4f& P10, const FQuat4f& P01, const FQuat4f& P11, float32 FracX, float32 FracY);
// FQuat4f FQuat4f::Slerp_NotNormalized(const FQuat4f& Quat1, const FQuat4f& Quat2, float32 Slerp);
// FQuat4f FQuat4f::Slerp(const FQuat4f& Quat1, const FQuat4f& Quat2, float32 Slerp);
// float32 FQuat4f::Error(const FQuat4f& Q1, const FQuat4f& Q2);
// float32 FQuat4f::ErrorAutoNormalize(const FQuat4f& A, const FQuat4f& B);
// FQuat4f FQuat4f::SlerpFullPath_NotNormalized(const FQuat4f& Quat1, const FQuat4f& Quat2, float32 Slerp);
// FQuat4f FQuat4f::SlerpFullPath(const FQuat4f& Quat1, const FQuat4f& Quat2, float32 Slerp);
// Inputs: Identity, Euler (0,0,90), Alpha/Slerp 0/0.5/1, FastBilerp
// all-identity corners, and a zero quaternion on the failure path.
// Expected observations: Identity is (0,0,0,1). Euler yaw turns Forward
// toward +Y. Lerp/Slerp at 0 and 1 match the endpoints. Error of Identity
// vs itself is 0; vs yaw is positive.
// Boundary/ownership: Identity is a shared constant. Interpolation returns
// new values. Zero-length Slerp is the diagnostic companion.

namespace TS_FQuat4f_NamespaceAndGlobalFunctions_01
{
	// FQuat4f::Identity is the shared (0,0,0,1) constant. Oracle: exact components. Not owned by the caller.
	bool Observe_Surface055_Nominal()
	{
		FQuat4f Identity = FQuat4f::Identity;
		return Identity.X == 0.0 && Identity.Y == 0.0 && Identity.Z == 0.0 && Identity.W == 1.0;
	}

	// MakeFromEuler(0,0,90) is yaw 90. Oracle: rotated Forward.Y > 0.9. Returns a new quaternion.
	bool Observe_MakeFromEuler_Nominal()
	{
		FQuat4f Yaw = FQuat4f::MakeFromEuler(FVector3f(0, 0, 90));
		FVector3f Rotated = Yaw.RotateVector(FVector3f::ForwardVector);
		return Rotated.Y > 0.9;
	}

	// FastLerp at 0/1 matches endpoints; mid has non-zero size. Inputs: Identity and yaw 90. New values.
	bool Observe_FastLerp_Nominal()
	{
		FQuat4f From = FQuat4f::Identity;
		FQuat4f To = FQuat4f(FRotator3f(0.0, 90.0, 0.0));
		FQuat4f Start = FQuat4f::FastLerp(From, To, 0.0);
		FQuat4f End = FQuat4f::FastLerp(From, To, 1.0);
		FQuat4f Mid = FQuat4f::FastLerp(From, To, 0.5);
		return Start.Equals(From) && End.Equals(To) && Mid.Size() > 0.0;
	}

	// FastBilerp of all-identity corners is identity at (0,0) and non-zero at (0.5,0.5). New values.
	bool Observe_FastBilerp_Nominal()
	{
		FQuat4f Identity = FQuat4f::Identity;
		FQuat4f Result = FQuat4f::FastBilerp(Identity, Identity, Identity, Identity, 0.5, 0.5);
		FQuat4f Corner = FQuat4f::FastBilerp(Identity, Identity, Identity, Identity, 0.0, 0.0);
		return Result.Size() > 0.0 && Corner.Equals(Identity);
	}

	// Slerp_NotNormalized at 0/1 matches endpoints. Inputs: Identity and yaw 90. New values.
	bool Observe_Slerp_NotNormalized_Nominal()
	{
		FQuat4f From = FQuat4f::Identity;
		FQuat4f To = FQuat4f(FRotator3f(0.0, 90.0, 0.0));
		FQuat4f Start = FQuat4f::Slerp_NotNormalized(From, To, 0.0);
		FQuat4f End = FQuat4f::Slerp_NotNormalized(From, To, 1.0);
		return Start.Equals(From) && End.Equals(To);
	}

	// Slerp at 0/1 matches endpoints; mid is normalized. Inputs: Identity and yaw 90. New values.
	bool Observe_Slerp_Nominal()
	{
		FQuat4f From = FQuat4f::Identity;
		FQuat4f To = FQuat4f(FRotator3f(0.0, 90.0, 0.0));
		FQuat4f Start = FQuat4f::Slerp(From, To, 0.0);
		FQuat4f End = FQuat4f::Slerp(From, To, 1.0);
		FQuat4f Mid = FQuat4f::Slerp(From, To, 0.5);
		return Start.Equals(From) && End.Equals(To) && Mid.IsNormalized();
	}

	// Error of Identity vs itself is 0; vs yaw 90 is positive. Does not mutate inputs.
	bool Observe_Error_Nominal()
	{
		float32 Same = FQuat4f::Error(FQuat4f::Identity, FQuat4f::Identity);
		float32 Different = FQuat4f::Error(FQuat4f::Identity, FQuat4f(FRotator3f(0.0, 90.0, 0.0)));
		return Same == 0.0 && Different > 0.0;
	}

	// ErrorAutoNormalize treats (0,0,0,2) as Identity; yaw 90 remains positive. Does not mutate inputs.
	bool Observe_ErrorAutoNormalize_Nominal()
	{
		FQuat4f Doubled(0.0, 0.0, 0.0, 2.0);
		float32 Same = FQuat4f::ErrorAutoNormalize(Doubled, FQuat4f::Identity);
		float32 Different = FQuat4f::ErrorAutoNormalize(FQuat4f::Identity, FQuat4f(FRotator3f(0.0, 90.0, 0.0)));
		return Same == 0.0 && Different > 0.0;
	}

	// SlerpFullPath_NotNormalized at 0/1 matches endpoints. Inputs: Identity and yaw 90. New values.
	bool Observe_SlerpFullPath_NotNormalized_Nominal()
	{
		FQuat4f From = FQuat4f::Identity;
		FQuat4f To = FQuat4f(FRotator3f(0.0, 90.0, 0.0));
		FQuat4f Start = FQuat4f::SlerpFullPath_NotNormalized(From, To, 0.0);
		FQuat4f End = FQuat4f::SlerpFullPath_NotNormalized(From, To, 1.0);
		return Start.Equals(From) && End.Equals(To);
	}

	// SlerpFullPath at 0/1 matches endpoints. Inputs: Identity and yaw 90. New values.
	bool Observe_SlerpFullPath_Nominal()
	{
		FQuat4f From = FQuat4f::Identity;
		FQuat4f To = FQuat4f(FRotator3f(0.0, 90.0, 0.0));
		FQuat4f Start = FQuat4f::SlerpFullPath(From, To, 0.0);
		FQuat4f End = FQuat4f::SlerpFullPath(From, To, 1.0);
		return Start.Equals(From) && End.Equals(To);
	}

	void ExerciseExpectedFailure()
	{
		FQuat4f Zero(0.0, 0.0, 0.0, 0.0);
		FQuat4f Result = FQuat4f::Slerp(Zero, Zero, 0.5);
	}
}
/** @end */

/**
 * @begin f-random-stream-behavior-01-expected-failure
 * @summary Observe FRandomStream constructors, Initialize overloads, GenerateNewSeed, RandRange, and VRand, with inverted integer range as the diagnostic companion. (expected failure path).
 */
// FRandomStream Stream(uint32 InSeed); void FRandomStream.Initialize(int32 InSeed);
// void FRandomStream.Initialize(uint32 InSeed); void FRandomStream.Initialize(FName InName);
// void FRandomStream.GenerateNewSeed();
// int32 FRandomStream.RandRange(int32 Min, int32 Max) const;
// float64 FRandomStream.RandRange(float64 Min, float64 Max) const;
// FVector FRandomStream.VRand() const;
// Inputs: Default stream, signed seed 123, unsigned seed 123, name n"SeedName",
// RandRange (1,1) and (1,1000), float range 0..10, two same-seed streams, and
// inverted (1,0) on the failure path.
// Expected observations: Signed and unsigned 123 share initial seed 123. Name
// initialize is deterministic across two streams. RandRange(1,1) is 1.
// Inclusive (1,1000) stays in range. Float range stays in 0..10. VRand size
// is near 1. Same seeds match the first draw.
// Boundary/ownership: Initialize and GenerateNewSeed replace the initial
// seed. Inverted integer RandRange is the diagnostic companion.

namespace TS_FRandomStream_Behavior_01
{
	bool Observe_Stream_Nominal()
	{
		FRandomStream DefaultStream;
		FRandomStream SignedStream(123);
		uint32 UnsignedSeed = 123;
		FRandomStream UnsignedStream(UnsignedSeed);
		return DefaultStream.GetInitialSeed() == 0 && SignedStream.GetInitialSeed() == 123 && UnsignedStream.GetInitialSeed() == 123;
	}

	bool Observe_Initialize_Nominal()
	{
		FRandomStream Stream;
		Stream.Initialize(123);
		uint32 UnsignedSeed = 123;
		FRandomStream UnsignedStream;
		UnsignedStream.Initialize(UnsignedSeed);
		FRandomStream Named;
		Named.Initialize(n"SeedName");
		FRandomStream NamedTwin;
		NamedTwin.Initialize(n"SeedName");
		return Stream.GetInitialSeed() == 123 && UnsignedStream.GetInitialSeed() == 123 && Named.GetUnsignedInt() == NamedTwin.GetUnsignedInt();
	}

	bool Observe_GenerateNewSeed_Nominal()
	{
		FRandomStream Stream(123);
		int Before = Stream.GetInitialSeed();
		Stream.GenerateNewSeed();
		int After = Stream.GetInitialSeed();
		FRandomStream Control(123);
		uint32 Draw = Stream.GetUnsignedInt();
		uint32 ControlDraw = Control.GetUnsignedInt();
		return After != Before && Draw != ControlDraw;
	}

	bool Observe_RandRange_Nominal()
	{
		FRandomStream Stream(123);
		FRandomStream Twin(123);
		int32 Point = Stream.RandRange(1, 1);
		int32 TwinPoint = Twin.RandRange(1, 1);
		int32 Span = Stream.RandRange(1, 1000);
		float64 FloatSpan = Stream.RandRange(0.0, 10.0);
		return Point == 1 && TwinPoint == 1 && Span >= 1 && Span <= 1000 && FloatSpan >= 0.0 && FloatSpan <= 10.0;
	}

	bool Observe_VRand_Nominal()
	{
		FRandomStream Stream(123);
		FRandomStream Twin(123);
		FVector Unit = Stream.VRand();
		FVector TwinUnit = Twin.VRand();
		return Unit.Size() > 0.9 && Unit.Size() < 1.1 && TwinUnit.X == Unit.X;
	}

	void ExerciseExpectedFailure()
	{
		FRandomStream Stream(123);
		int32 Invalid = Stream.RandRange(1, 0);
	}
}
/** @end */

/**
 * @begin f-range-behavior-01-expected-failure
 * @summary Observe inclusive closed float bounds, half-open ranges, inclusive intervals, and the open-bound GetValue diagnostic path. (expected failure path).
 */
// FFloatRange Range(float32 Lower, float32 Upper);
// FFloatInterval Interval(float32 Min, float32 Max);
// Inputs: Bound 4, range [1,5), interval [2,6], inverted range [5,1), and
// zero interval [0,0].
// Expected observations: Bound GetValue is 4. Range contains 1 and not 5.
// Interval contains both endpoints and Size is 4. Inverted range is empty.
// Boundary/ownership: Range(Lower, Upper) is half-open [Lower, Upper).
// Interval is inclusive. GetValue on an open bound is native-undefined.

namespace TS_FRange_Behavior_01
{
	bool Observe_Bound_Nominal()
	{
		FFloatRangeBound Bound(4.0);
		return Bound.IsClosed() && Bound.IsInclusive() && Bound.GetValue() == 4.0;
	}

	bool Observe_Range_Nominal()
	{
		FFloatRange Range(1.0, 5.0);
		FFloatRange Inverted(5.0, 1.0);
		return Range.Contains(1.0) && !Range.Contains(5.0) && Range.Contains(4.0) && Inverted.IsEmpty();
	}

	bool Observe_Interval_Nominal()
	{
		FFloatInterval Interval(2.0, 6.0);
		FFloatInterval Zero(0.0, 0.0);
		return Interval.Contains(2.0) && Interval.Contains(6.0) && Interval.Size() == 4.0 && Zero.Size() == 0.0 && Zero.Contains(0.0);
	}

	void ExerciseExpectedFailure()
	{
		FFloatRangeBound Open = FFloatRangeBound::Open();
		float32 Invalid = Open.GetValue();
	}
}
/** @end */

/**
 * @begin f-range-namespace-and-global-functions-01-expected-failure
 * @summary Observe FFloatRange::Difference pieces, empty coverage, and the open-bound GetValue diagnostic path. (expected failure path).
 */
// const FFloatRange& B);
// Inputs: A [0,10) minus B [2,4), A fully covered by a wider B, and identical
// ranges. Open bound GetValue is the diagnostic companion.
// Expected observations: Partial difference yields two pieces, one containing
// 1 and one containing 8. Full coverage and identical ranges yield empty
// arrays.
// Boundary/ownership: Difference returns new range pieces of A not covered by
// B. It does not mutate A or B. GetValue on an open bound is native-undefined.

namespace TS_FRange_NamespaceAndGlobalFunctions_01
{
	bool Observe_Difference_Nominal()
	{
		FFloatRange Whole(0.0, 10.0);
		FFloatRange Hole(2.0, 4.0);
		TArray<FFloatRange> Pieces = FFloatRange::Difference(Whole, Hole);
		TArray<FFloatRange> Covered = FFloatRange::Difference(Whole, FFloatRange(-1.0, 11.0));
		TArray<FFloatRange> Identical = FFloatRange::Difference(Whole, FFloatRange(0.0, 10.0));
		return Pieces.Num() == 2 && (Pieces[0].Contains(1.0) || Pieces[1].Contains(1.0)) && (Pieces[0].Contains(8.0) || Pieces[1].Contains(8.0)) && !Pieces[0].Contains(3.0) && !Pieces[1].Contains(3.0) && Covered.Num() == 0 && Identical.Num() == 0;
	}

	void ExerciseExpectedFailure()
	{
		FFloatRangeBound Open = FFloatRangeBound::Open();
		float32 Invalid = Open.GetValue();
	}
}
/** @end */

/**
 * @begin f-string-index-and-iteration-01-expected-failure
 * @summary Observe IsValidIndex for empty strings, first/last positions, and the invalid index diagnostic companion. (expected failure path).
 */
// on "ab". -1 and Len() are false.
// Boundary/ownership: Index addresses a UTF-16 code unit, not a glyph. The
// query does not mutate the string.

namespace TS_FString_IndexAndIteration_01
{
	bool Observe_IsValidIndex_Nominal()
	{
		FString Empty;
		FString Text = "ab";
		return !Empty.IsValidIndex(0) && Text.IsValidIndex(0) && Text.IsValidIndex(1) && !Text.IsValidIndex(2) && !Text.IsValidIndex(-1);
	}

	void ExerciseExpectedFailure()
	{
		FString Text = "a";
		int16 OutOfRange = Text[Text.Len()];
	}
}
/** @end */

/**
 * @begin f-string-mutation-and-lifecycle-01-expected-failure
 * @summary Observe append/insert/empty/reset/reserve/shrink mutations and the returned FString& alias from Append. (expected failure path).
 */
// FString& FString.AppendChar(int16 Character); void FString.AppendInt(int32 InNum);
// void FString.InsertAt(int32 Index, int16 Character);
// void FString.InsertAt(int32 Index, const FString& Characters);
// void FString.Empty(); void FString.Empty(int Slack);
// void FString.Reset(int NewReservedSize = 0); void FString.Reserve(int Count);
// void FString.Shrink();
// Inputs: Seeded "ab", Other "c", char 100 ('d'), int 7, insert at 1, Empty
// then restore via Append, Reserve(16), Shrink.
// Expected observations: Append returns this and the later read sees the
// suffix. InsertAt shifts characters. Empty yields length 0. Reset also
// yields length 0 while remaining usable.
// Boundary/ownership: Append returns an alias to this string. Empty releases
// storage; Reset may retain capacity.

namespace TS_FString_MutationAndLifecycle_01
{
	bool Observe_Append_Nominal()
	{
		FString Text = "ab";
		FString& Alias = Text.Append("c");
		Alias.Append("d");
		return Text == "abcd";
	}

	bool Observe_AppendChar_Nominal()
	{
		FString Text = "ab";
		Text.AppendChar(99);
		return Text == "abc";
	}

	bool Observe_AppendInt_Nominal()
	{
		FString Text = "n";
		Text.AppendInt(7);
		Text.AppendInt(0);
		return Text.Contains("7") && Text.Contains("0");
	}

	bool Observe_InsertAt_Nominal()
	{
		FString Text = "ac";
		Text.InsertAt(1, 98);
		Text.InsertAt(1, "XY");
		return Text == "aXYbc";
	}

	bool Observe_Empty_Nominal()
	{
		FString Text = "abc";
		Text.Empty();
		bool bEmptyNoSlack = Text.IsEmpty();
		Text = "abc";
		Text.Empty(8);
		return bEmptyNoSlack && Text.IsEmpty();
	}

	bool Observe_Reset_Nominal()
	{
		FString Text = "abc";
		Text.Reset();
		bool bDefaultResetEmpty = Text.IsEmpty();
		Text = "abc";
		Text.Reset(4);
		return bDefaultResetEmpty && Text.IsEmpty();
	}

	bool Observe_Reserve_Nominal()
	{
		FString Text = "ab";
		int Before = Text.Len();
		Text.Reserve(16);
		return Before == 2 && Text.Len() == 2 && Text == "ab";
	}

	bool Observe_Shrink_Nominal()
	{
		FString Text = "ab";
		Text.Reserve(32);
		Text.Shrink();
		return Text == "ab";
	}

	void ExerciseExpectedFailure()
	{
		FString Text = "ab";
		Text.InsertAt(8, 65);
	}
}
/** @end */

/**
 * @begin f-string-mutation-and-lifecycle-02-expected-failure
 * @summary Observe removal helpers and generic Append of contributed/type-erased values. (expected failure path).
 */
// void FString.RemoveSpacesInline();
// bool FString.RemoveFromStart(const FString& Prefix, ESearchCase SearchCase = ESearchCase::IgnoreCase);
// bool FString.RemoveFromEnd(const FString& Suffix, ESearchCase SearchCase = ESearchCase::IgnoreCase);
// Text.Append(ContributedValue); FString& FString.Append(const ?& Value);
// Inputs: "a b c", "AlphaBeta", prefixes/suffixes "alpha"/"beta", contributed
// int 7, Count 0 as a no-op remove.
// Expected observations: RemoveAt(2,1) drops one code unit. RemoveSpacesInline
// yields "abc". Matching RemoveFromStart/End return true and mutate; missing
// prefixes return false.
// Boundary/ownership: RemoveAt past Len is the diagnostic path. Append of a
// type-erased value copies formatted text.

namespace TS_FString_MutationAndLifecycle_02
{
	bool Observe_RemoveAt_Nominal()
	{
		FString Text = "abcd";
		Text.RemoveAt(1, 2);
		Text.RemoveAt(0, 0);
		return Text == "ad";
	}

	bool Observe_RemoveSpacesInline_Nominal()
	{
		FString Text = "a b c";
		Text.RemoveSpacesInline();
		Text.RemoveSpacesInline();
		return Text == "abc";
	}

	bool Observe_RemoveFromStart_Nominal()
	{
		FString Text = "AlphaBeta";
		bool bRemoved = Text.RemoveFromStart("alpha");
		bool bMissing = Text.RemoveFromStart("zzz");
		return bRemoved && Text.StartsWith("Beta") && !bMissing;
	}

	bool Observe_RemoveFromEnd_Nominal()
	{
		FString Text = "AlphaBeta";
		bool bRemoved = Text.RemoveFromEnd("beta");
		bool bMissing = Text.RemoveFromEnd("zzz");
		return bRemoved && Text.EndsWith("Alpha") && !bMissing;
	}

	bool Observe_Append_Nominal()
	{
		FString Text = "n";
		int32 Value = 7;
		Text.Append(Value);
		FString& Alias = Text.Append(8);
		Alias.Append("x");
		return Text.Contains("7") && Text.Contains("8") && Text.EndsWith("x");
	}

	void ExerciseExpectedFailure()
	{
		FString Text = "ab";
		Text.RemoveAt(8, 1);
	}
}
/** @end */

/**
 * @begin f-string-operators-01-expected-failure
 * @summary Observe case-sensitive equality, concatenation, and UTF-16 index aliasing, including out-of-range as the diagnostic path. (expected failure path).
 */
// Text + ContributedValue; Text + Value;
// Inputs: "alpha"/"alpha" vs "Alpha", empty Other, index 0 and last index,
// integer 7 as contributed concatenation.
// Expected observations: Case-sensitive equality is true only for exact
// contents. + returns a new string. Text[0] aliases the first code unit and
// a write is visible on a later read.
// Boundary/ownership: Index is a zero-based UTF-16 code unit. Out-of-range
// access is the expected failure.

namespace TS_FString_Operators_01
{
	bool Observe_Equality_Nominal()
	{
		FString Text = "alpha";
		FString Other = "alpha";
		FString Mixed = "Alpha";
		FString Empty = "";
		return (Text == Other) && !(Text == Mixed) && !(Text == Empty);
	}

	bool Observe_Addition_Nominal()
	{
		FString Left = "alpha";
		FString Right = "beta";
		FString Combined = Left + Right;
		FString WithInt = Left + 7;
		int32 Value = 8;
		FString WithValue = Left + Value;
		return Combined == "alphabeta" && Left == "alpha" && WithInt.Contains("alpha") && WithInt.Contains("7") && WithValue.Contains("8");
	}

	bool Observe_Index_Nominal()
	{
		FString Text = "ab";
		int16 First = Text[0];
		int16 Last = Text[1];
		Text[0] = 99;
		const FString ConstText = "ab";
		int16 ConstFirst = ConstText[0];
		return First == 97 && Last == 98 && Text[0] == 99 && Text.StartsWith("c") && ConstFirst == 97;
	}

	void ExerciseExpectedFailure()
	{
		FString Text = "a";
		int16 OutOfRange = Text[4];
	}
}
/** @end */

/**
 * @begin f-string-queries-01-expected-failure
 * @summary Observe emptiness, length, numeric detection, find/contains, char search, prefix/suffix, and wildcard matching. (expected failure path).
 */
// bool FString.IsNumeric() const;
// int FString.Find(const FString& SubStr, ESearchCase SearchCase = ESearchCase::IgnoreCase, ESearchDir SearchDir = ESearchDir::FromStart, int StartPosition = -1) const;
// bool FString.Contains(const FString& SubStr, ...);
// bool FString.FindChar(int16 Char, int& Index) const;
// bool FString.FindLastChar(int16 Char, int& Index) const;
// bool FString.StartsWith(...); bool FString.EndsWith(...);
// bool FString.MatchesWildcard(...) const;
// Inputs: "", "7", "AlphaBetaAlpha", needle "Alpha", char 65 ('A'), wildcard
// "A*a", and INDEX_NONE as the missing-match sentinel.
// Expected observations: Empty is empty and length 0. "7" is numeric. Find
// returns 0 then a later index from the end. Missing needles return
// INDEX_NONE. FindChar writes Index on success.
// Boundary/ownership: Find does not mutate. Out Index is written only on
// successful FindChar/FindLastChar.

namespace TS_FString_Queries_01
{
	bool Observe_IsEmpty_Nominal()
	{
		FString Empty;
		FString Text = "x";
		return Empty.IsEmpty() && !Text.IsEmpty();
	}

	bool Observe_Len_Nominal()
	{
		FString Empty;
		FString Text = "ab";
		return Empty.Len() == 0 && Text.Len() == 2;
	}

	bool Observe_IsNumeric_Nominal()
	{
		return FString("7").IsNumeric() && !FString("a7").IsNumeric() && !FString("").IsNumeric();
	}

	bool Observe_Find_Nominal()
	{
		FString Text = "AlphaBetaAlpha";
		int First = Text.Find("Alpha");
		int FromEnd = Text.Find("Alpha", ESearchCase::IgnoreCase, ESearchDir::FromEnd);
		int Missing = Text.Find("zzz");
		return First == 0 && FromEnd > First && Missing == INDEX_NONE;
	}

	bool Observe_Contains_Nominal()
	{
		FString Text = "AlphaBeta";
		return Text.Contains("beta") && !Text.Contains("zzz");
	}

	bool Observe_FindChar_Nominal()
	{
		FString Text = "ABA";
		int Index = -2;
		bool bFound = Text.FindChar(65, Index);
		int MissingIndex = -2;
		bool bMissing = Text.FindChar(90, MissingIndex);
		return bFound && Index == 0 && !bMissing;
	}

	bool Observe_FindLastChar_Nominal()
	{
		FString Text = "ABA";
		int Index = -2;
		bool bFound = Text.FindLastChar(65, Index);
		return bFound && Index == 2;
	}

	bool Observe_StartsWith_Nominal()
	{
		FString Text = "AlphaBeta";
		return Text.StartsWith("alpha") && !Text.StartsWith("Beta");
	}

	bool Observe_EndsWith_Nominal()
	{
		FString Text = "AlphaBeta";
		return Text.EndsWith("beta") && !Text.EndsWith("Alpha");
	}

	bool Observe_MatchesWildcard_Nominal()
	{
		FString Text = "AlphaBeta";
		return Text.MatchesWildcard("A*a") && !Text.MatchesWildcard("Z*");
	}

	void ExerciseExpectedFailure()
	{
		FString Text = "a";
		int16 OutOfRange = Text[8];
	}
}
/** @end */

/**
 * @begin function-library-mixins-queries-01-expected-failure
 * @summary Observe ULevelStreaming editor visibility, FRuntimeFloatCurve key count, and URuntimeFloatCurveMixinLibrary::GetTimeRange out writeback. (expected failure path).
 */
// int FRuntimeFloatCurve.GetNumKeys() const;
// void URuntimeFloatCurveMixinLibrary::GetTimeRange(const FRuntimeFloatCurve& Target, float32&out MinTime, float32&out MaxTime);
// Inputs: A transient ULevelStreamingDynamic, an empty FRuntimeFloatCurve,
// the same curve after AddDefaultKey at 0.5/1.25 and 3.0/9.5, and a null
// ULevelStreaming receiver as the diagnostic path.
// Expected observations: Two newly constructed streaming levels report the
// same editor visibility request. Empty GetNumKeys is 0; seeded GetNumKeys
// is 2. GetTimeRange writes 0,0 for empty and 0.5,3.0 after keys. Out values
// are recorded before and after each call.
// Boundary/ownership: GetTimeRange writes through out parameters; it does not
// own the curve. GetShouldBeVisibleInEditor on a null handle is Null pointer
// access and lives in ExerciseExpectedFailure.

namespace TS_FunctionLibraryMixins_Queries_01
{
	bool Observe_GetShouldBeVisibleInEditor_Nominal()
	{
		ULevelStreamingDynamic First = Cast<ULevelStreamingDynamic>(
			NewObject(GetTransientPackage(), ULevelStreamingDynamic::StaticClass(), n"TSFunctionLibraryMixinsStreamingLevelA", true));
		ULevelStreamingDynamic Second = Cast<ULevelStreamingDynamic>(
			NewObject(GetTransientPackage(), ULevelStreamingDynamic::StaticClass(), n"TSFunctionLibraryMixinsStreamingLevelB", true));
		if (First is null || Second is null)
		{
			throw("TS_FunctionLibraryMixins_Queries_01 setup: required LevelStreaming is null");
		}
		return First.GetShouldBeVisibleInEditor() == Second.GetShouldBeVisibleInEditor();
	}

	bool Observe_GetNumKeys_Nominal()
	{
		FRuntimeFloatCurve Empty;
		FRuntimeFloatCurve Seeded;
		Seeded.AddDefaultKey(0.5f, 1.25f);
		Seeded.AddDefaultKey(3.0f, 9.5f);
		return Empty.GetNumKeys() == 0 && Seeded.GetNumKeys() == 2;
	}

	bool Observe_GetTimeRange_Nominal()
	{
		FRuntimeFloatCurve Empty;
		float32 EmptyMinBefore = -1.0f;
		float32 EmptyMaxBefore = -1.0f;
		float32 EmptyMin = EmptyMinBefore;
		float32 EmptyMax = EmptyMaxBefore;
		URuntimeFloatCurveMixinLibrary::GetTimeRange(Empty, EmptyMin, EmptyMax);

		FRuntimeFloatCurve Seeded;
		Seeded.AddDefaultKey(0.5f, 1.25f);
		Seeded.AddDefaultKey(3.0f, 9.5f);
		float32 SeededMinBefore = -1.0f;
		float32 SeededMaxBefore = -1.0f;
		float32 SeededMin = SeededMinBefore;
		float32 SeededMax = SeededMaxBefore;
		URuntimeFloatCurveMixinLibrary::GetTimeRange(Seeded, SeededMin, SeededMax);
		return EmptyMin == 0.0f &&
			EmptyMax == 0.0f &&
			EmptyMin != EmptyMinBefore &&
			EmptyMax != EmptyMaxBefore &&
			SeededMin == 0.5f &&
			SeededMax == 3.0f &&
			SeededMin != SeededMinBefore &&
			SeededMax != SeededMaxBefore;
	}

	void ExerciseExpectedFailure()
	{
		ULevelStreaming NullLevel = nullptr;
		bool bNullReceiver = NullLevel.GetShouldBeVisibleInEditor();
	}
}
/** @end */

/**
 * @begin f-vector-operators-01-expected-failure
 * @summary Observe FVector value-returning arithmetic, subscript, equality, and string concatenation, including invalid index. (expected failure path).
 */
// Vector * Scale; Vector / Scale; Vector[Index]; ConstVector[Index];
// Vector == Other; Text + Vector;
// Inputs: (2,4,6), Other (1,1,1), Scale 2, Divisor 2, index 0/2, prefix "v:",
// invalid index 3.
// Expected observations: + is (3,5,7). Component * is (2,8,18). * 2 doubles.
// [0] is X and [2] is Z. Copies compare true. Text + Vector is longer than
// the prefix. Index write mutates Y.
// Boundary/ownership: Value-returning operators do not mutate Vector.
// Index 0..2 selects XYZ. Out-of-range is the diagnostic path.

namespace TS_FVector_Operators_01
{
	// Vector + Other and FString + Vector: (2,4,6)+(1,1,1) is (3,*,7); concat grows; source stays 2.
	bool Observe_Addition_Nominal()
	{
		FVector Vector(2, 4, 6);
		FVector Sum = Vector + FVector(1, 1, 1);
		FString Combined = FString("v:") + Vector;
		return Sum.X == 3.0 && Sum.Z == 7.0 && Combined.Len() > 2 && Vector.X == 2.0;
	}

	// Vector - Other: (2,4,6)-(1,1,1) is (1,*,5). Source is unchanged.
	bool Observe_Subtraction_Nominal()
	{
		FVector Vector(2, 4, 6);
		FVector Difference = Vector - FVector(1, 1, 1);
		return Difference.X == 1.0 && Difference.Z == 5.0 && Vector.X == 2.0;
	}

	// Vector * Other is per-component: (2,4,6)*(1,2,3) is (2,8,18). Source Y stays 4.
	bool Observe_Surface014_Nominal()
	{
		FVector Vector(2, 4, 6);
		FVector Product = Vector * FVector(1, 2, 3);
		return Product.X == 2.0 && Product.Y == 8.0 && Product.Z == 18.0 && Vector.Y == 4.0;
	}

	// Vector / Other is per-component: (2,4,6)/(2,2,3) is (1,2,2).
	bool Observe_Surface015_Nominal()
	{
		FVector Vector(2, 4, 6);
		FVector Quotient = Vector / FVector(2, 2, 3);
		return Quotient.X == 1.0 && Quotient.Y == 2.0 && Quotient.Z == 2.0;
	}

	// Vector * Scale: (2,4,6)*2 is (4,*,12). Source X stays 2.
	bool Observe_Surface016_Nominal()
	{
		FVector Vector(2, 4, 6);
		FVector Scaled = Vector * 2.0;
		return Scaled.X == 4.0 && Scaled.Z == 12.0 && Vector.X == 2.0;
	}

	// Vector / Scale: (2,4,6)/2 is (1,2,3).
	bool Observe_Surface017_Nominal()
	{
		FVector Vector(2, 4, 6);
		FVector Quotient = Vector / 2.0;
		return Quotient.X == 1.0 && Quotient.Y == 2.0 && Quotient.Z == 3.0;
	}

	// Vector[Index]: [0] is X, [2] is Z, write [1] mutates Y. Const index reads Z. Range 0..2.
	bool Observe_Index_Nominal()
	{
		FVector Vector(2, 4, 6);
		const FVector ConstVector(2, 4, 6);
		float64 X = Vector[0];
		float64 Z = Vector[2];
		Vector[1] = 9.0;
		float64 ConstZ = ConstVector[2];
		return X == 2.0 && Z == 6.0 && Vector.Y == 9.0 && ConstZ == 6.0 && ConstVector.Y == 4.0;
	}

	// Vector == Other is exact: copies compare true; Z differs false.
	bool Observe_Equality_Nominal()
	{
		FVector Left(2, 4, 6);
		FVector Right(2, 4, 6);
		FVector Different(2, 4, 7);
		return (Left == Right) && !(Left == Different);
	}

	void ExerciseExpectedFailure()
	{
		FVector Vector(2, 4, 6);
		float64 Invalid = Vector[3];
	}
}
/** @end */

/**
 * @begin f-vector2-d-operators-01-expected-failure
 * @summary Observe FVector2D value-returning arithmetic, scalar bias, and subscript, including invalid index. (expected failure path).
 */
// Vector * Scale; Vector / Scale; Vector + Bias; Vector - Bias; Vector[Index];
// ConstVector[Index].
// Inputs: (2,4), Other (1,1), Scale 2, Divisor 2, Bias 1, index 0/1, invalid
// index 2.
// Expected observations: + is (3,5). Component * is (2,8). * 2 is (4,8).
// + Bias is (3,5). [0] is X. Index write mutates Y. Const index reads X.
// Boundary/ownership: Value-returning operators do not mutate Vector.
// Index 0/1 are X/Y. Out-of-range is the diagnostic path.

namespace TS_FVector2D_Operators_01
{
	// Vector + Other and Vector + Bias: (2,4)+(1,1) and +1 are (3,5). Source X stays 2.
	bool Observe_Addition_Nominal()
	{
		FVector2D Vector(2, 4);
		FVector2D Sum = Vector + FVector2D(1, 1);
		FVector2D Biased = Vector + 1.0;
		return Sum.X == 3.0 && Sum.Y == 5.0 && Biased.X == 3.0 && Biased.Y == 5.0 && Vector.X == 2.0;
	}

	// Vector - Other and Vector - Bias: (2,4)-(1,1) and -1 are (1,3).
	bool Observe_Subtraction_Nominal()
	{
		FVector2D Vector(2, 4);
		FVector2D Difference = Vector - FVector2D(1, 1);
		FVector2D Biased = Vector - 1.0;
		return Difference.X == 1.0 && Difference.Y == 3.0 && Biased.X == 1.0 && Biased.Y == 3.0;
	}

	// Vector * Other is per-component: (2,4)*(1,2) is (2,8). Source Y stays 4.
	bool Observe_Surface011_Nominal()
	{
		FVector2D Vector(2, 4);
		FVector2D Product = Vector * FVector2D(1, 2);
		return Product.X == 2.0 && Product.Y == 8.0 && Vector.Y == 4.0;
	}

	// Vector / Other is per-component: (2,4)/(2,2) is (1,2).
	bool Observe_Surface012_Nominal()
	{
		FVector2D Vector(2, 4);
		FVector2D Quotient = Vector / FVector2D(2, 2);
		return Quotient.X == 1.0 && Quotient.Y == 2.0;
	}

	// Vector * Scale: (2,4)*2 is (4,8). Source X stays 2.
	bool Observe_Surface013_Nominal()
	{
		FVector2D Vector(2, 4);
		FVector2D Scaled = Vector * 2.0;
		return Scaled.X == 4.0 && Scaled.Y == 8.0 && Vector.X == 2.0;
	}

	// Vector / Scale: (2,4)/2 is (1,2).
	bool Observe_Surface014_Nominal()
	{
		FVector2D Vector(2, 4);
		FVector2D Quotient = Vector / 2.0;
		return Quotient.X == 1.0 && Quotient.Y == 2.0;
	}

	// Vector[Index]: [0] is X, [1] is Y, write [1] mutates Y. Const index reads X. Range 0..1.
	bool Observe_Index_Nominal()
	{
		FVector2D Vector(2, 4);
		const FVector2D ConstVector(2, 4);
		float64 X = Vector[0];
		float64 Y = Vector[1];
		Vector[1] = 9.0;
		float64 ConstX = ConstVector[0];
		return X == 2.0 && Y == 4.0 && Vector.Y == 9.0 && ConstX == 2.0 && ConstVector.Y == 4.0;
	}

	void ExerciseExpectedFailure()
	{
		FVector2D Vector(2, 4);
		float64 Invalid = Vector[2];
	}
}
/** @end */

/**
 * @begin f-vector2f-operators-01-expected-failure
 * @summary Observe FVector2f subscript write/read and equality, including invalid index. (expected failure path).
 */
// bool bEqual = Vector == Other.
// Inputs: (2,4), index 0/1, written Y 9, identical copy, different Y, invalid
// index 2.
// Expected observations: [0] is X. Writing [1] mutates Y. Copies compare
// true. Different Y compares false.
// Boundary/ownership: Index 0/1 are X/Y. Out-of-range is the diagnostic path.

namespace TS_FVector2f_Operators_01
{
	bool Observe_Index_Nominal()
	{
		FVector2f Vector(2.0f, 4.0f);
		float32 X = Vector[0];
		Vector[1] = 9.0f;
		float32 Y = Vector[1];
		return X == 2.0f && Y == 9.0f && Vector.Y == 9.0f;
	}

	bool Observe_Equality_Nominal()
	{
		FVector2f Left(2.0f, 4.0f);
		FVector2f Right(2.0f, 4.0f);
		FVector2f Different(2.0f, 5.0f);
		return (Left == Right) && !(Left == Different);
	}

	void ExerciseExpectedFailure()
	{
		FVector2f Vector(2.0f, 4.0f);
		float32 Invalid = Vector[2];
	}
}
/** @end */

/**
 * @begin f-vector3f-operators-01-expected-failure
 * @summary Observe FVector3f subscript aliasing and equality, including invalid index. (expected failure path).
 */
// bool bEqual = Left == Right.
// Inputs: (2,4,6), index 0/2, written Y 9, identical copy, different Z,
// invalid index 3.
// Expected observations: [0] is X, [2] is Z. Writing [1] mutates Y through
// the returned reference. Copies compare true.
// Boundary/ownership: Index 0..2 selects XYZ. Out-of-range is the diagnostic
// path.

namespace TS_FVector3f_Operators_01
{
	bool Observe_Index_Nominal()
	{
		FVector3f Vector(2.0f, 4.0f, 6.0f);
		float32 X = Vector[0];
		float32 Z = Vector[2];
		Vector[1] = 9.0f;
		return X == 2.0f && Z == 6.0f && Vector.Y == 9.0f;
	}

	bool Observe_Equality_Nominal()
	{
		FVector3f Left(2.0f, 4.0f, 6.0f);
		FVector3f Right(2.0f, 4.0f, 6.0f);
		FVector3f Different(2.0f, 4.0f, 7.0f);
		return (Left == Right) && !(Left == Different);
	}

	void ExerciseExpectedFailure()
	{
		FVector3f Vector(2.0f, 4.0f, 6.0f);
		float32 Invalid = Vector[3];
	}
}
/** @end */

/**
 * @begin f-vector4-operators-01-expected-failure
 * @summary Observe FVector4 subscript aliasing and equality, including invalid index. (expected failure path).
 */
// bool bEqual = Left == Right.
// Inputs: (2,4,6,8), index 0 and 3, written Y 9, identical copy, different W,
// invalid index 4.
// Expected observations: [0] is X, [3] is W. Writing [1] mutates Y through
// the native non-const reference. Copies compare true.
// Boundary/ownership: Index 0..3 selects XYZW. Out-of-range is the
// diagnostic path.

namespace TS_FVector4_Operators_01
{
	bool Observe_Index_Nominal()
	{
		FVector4 Vector(2, 4, 6, 8);
		float64 X = Vector[0];
		float64 W = Vector[3];
		Vector[1] = 9.0;
		return X == 2.0 && W == 8.0 && Vector.Y == 9.0;
	}

	bool Observe_Equality_Nominal()
	{
		FVector4 Left(2, 4, 6, 8);
		FVector4 Right(2, 4, 6, 8);
		FVector4 Different(2, 4, 6, 9);
		return (Left == Right) && !(Left == Different);
	}

	void ExerciseExpectedFailure()
	{
		FVector4 Vector(2, 4, 6, 8);
		float64 Invalid = Vector[4];
	}
}
/** @end */

/**
 * @begin f-vector4f-operators-01-expected-failure
 * @summary Observe FVector4f value-returning arithmetic, subscript, equality, and string concatenation, including invalid index. (expected failure path).
 */
// Vector[Index]; Vector == Other; Text + Vector.
// Inputs: (2,4,6,8), Other (1,1,1,1), Scale 2, Divisor 2, index 0/3, written
// Y 9, prefix "v:", invalid index 4.
// Expected observations: + is (3,5,7,9). * 2 doubles W to 16. [0] is X and
// [3] is W. Writing [1] mutates Y. Copies compare true. Text + Vector is
// longer than the prefix.
// Boundary/ownership: Value-returning operators do not mutate. Index 0..3
// selects XYZW. Out-of-range is the diagnostic path.

namespace TS_FVector4f_Operators_01
{
	// Vector + Other is (3,5,7,9). FString + Vector grows past the "v:" prefix.
	bool Observe_Addition_Nominal()
	{
		FVector4f Vector(2.0f, 4.0f, 6.0f, 8.0f);
		FVector4f Sum = Vector + FVector4f(1.0f, 1.0f, 1.0f, 1.0f);
		FString Combined = FString("v:") + Vector;
		return Sum.X == 3.0f && Sum.W == 9.0f && Combined.Len() > 2 && Vector.W == 8.0f;
	}

	// Vector - Other is (1,3,5,7) and does not mutate Vector.
	bool Observe_Subtraction_Nominal()
	{
		FVector4f Vector(2.0f, 4.0f, 6.0f, 8.0f);
		FVector4f Difference = Vector - FVector4f(1.0f, 1.0f, 1.0f, 1.0f);
		return Difference.X == 1.0f && Difference.W == 7.0f && Vector.W == 8.0f;
	}

	// Vector * 2 doubles W to 16 and does not mutate Vector.
	bool Observe_Surface014_Nominal()
	{
		FVector4f Vector(2.0f, 4.0f, 6.0f, 8.0f);
		FVector4f Scaled = Vector * 2.0f;
		return Scaled.X == 4.0f && Scaled.W == 16.0f && Vector.W == 8.0f;
	}

	// Vector / 2 halves W to 4.
	bool Observe_Surface015_Nominal()
	{
		FVector4f Vector(2.0f, 4.0f, 6.0f, 8.0f);
		FVector4f Quotient = Vector / 2.0f;
		return Quotient.X == 1.0f && Quotient.W == 4.0f;
	}

	// Subscript [0] is X, [3] is W, and writing [1] mutates Y.
	bool Observe_Index_Nominal()
	{
		FVector4f Vector(2.0f, 4.0f, 6.0f, 8.0f);
		float32 X = Vector[0];
		float32 W = Vector[3];
		Vector[1] = 9.0f;
		return X == 2.0f && W == 8.0f && Vector.Y == 9.0f;
	}

	// Copies compare true; a different W compares false.
	bool Observe_Equality_Nominal()
	{
		FVector4f Left(2.0f, 4.0f, 6.0f, 8.0f);
		FVector4f Right(2.0f, 4.0f, 6.0f, 8.0f);
		FVector4f Different(2.0f, 4.0f, 6.0f, 9.0f);
		return (Left == Right) && !(Left == Different);
	}

	void ExerciseExpectedFailure()
	{
		FVector4f Vector(2.0f, 4.0f, 6.0f, 8.0f);
		float32 Invalid = Vector[4];
	}
}
/** @end */

/**
 * @begin input-events-index-and-iteration-01-expected-failure
 * @summary Observe legacy user, pointer, and touchpad indices on default and empty input events. (expected failure path).
 */
// uint32 PointerEvent.GetUserIndex() const;
// uint32 PointerEvent.GetPointerIndex() const;
// uint32 PointerEvent.GetTouchpadIndex() const;
// uint32 NavigationEvent.GetUserIndex() const;
// uint32 AnalogInputEvent.GetUserIndex() const;
// uint32 CharacterEvent.GetUserIndex() const;
// Inputs: Default-constructed key, pointer, navigation, analog, and character
// events as the empty index state. First valid index is 0.
// Expected observations: Empty events report user index 0. Pointer index is 0.
// Touchpad index is 0 because the bind always returns 0.
// Boundary/ownership: These queries do not mutate the event. The bind does
// not throw on the empty event; out-of-range pointer identity is not a native
// diagnostic on these getters.

namespace TS_InputEvents_IndexAndIteration_01
{
	bool Observe_GetUserIndex_Nominal()
	{
		FKeyEvent KeyEvent;
		FPointerEvent PointerEvent;
		FNavigationEvent NavigationEvent;
		FAnalogInputEvent AnalogInputEvent;
		FCharacterEvent CharacterEvent;
		return KeyEvent.GetUserIndex() == 0 &&
			PointerEvent.GetUserIndex() == 0 &&
			NavigationEvent.GetUserIndex() == 0 &&
			AnalogInputEvent.GetUserIndex() == 0 &&
			CharacterEvent.GetUserIndex() == 0;
	}

	bool Observe_GetPointerIndex_Nominal()
	{
		FPointerEvent PointerEvent;
		return PointerEvent.GetPointerIndex() == 0;
	}

	bool Observe_GetTouchpadIndex_Nominal()
	{
		FPointerEvent PointerEvent;
		return PointerEvent.GetTouchpadIndex() == 0;
	}

	void ExerciseExpectedFailure()
	{
		FPointerEvent PointerEvent;
		uint32 InvalidCompanion = PointerEvent.GetPointerIndex();
	}
}
/** @end */

/**
 * @begin json-namespace-and-global-functions-01-expected-failure
 * @summary Observe EJsonType enumerators and Json::ValueTypeToString. Each function returns the exact comparison for the C++ runner. (expected failure path).
 */
// FString Json::ValueTypeToString(EJsonType T);
// Inputs: Each enumerator, including None as the empty/invalid kind.
// Expected observations: Enumerators are distinct. ValueTypeToString of
// String is "String" and differs from None.
// Boundary/ownership: ValueTypeToString returns a stable display name and
// does not allocate a JSON value.

namespace TS_Json_NamespaceAndGlobalFunctions_01
{
	// EJsonType::None is distinct from Null.
	bool Observe_Surface002_Nominal()
	{
		return EJsonType::None != EJsonType::Null;
	}

	// EJsonType::Null is distinct from String.
	bool Observe_Surface003_Nominal()
	{
		return EJsonType::Null != EJsonType::String;
	}

	// EJsonType::String is distinct from Number.
	bool Observe_Surface004_Nominal()
	{
		return EJsonType::String != EJsonType::Number;
	}

	// EJsonType::Number is distinct from Boolean.
	bool Observe_Surface005_Nominal()
	{
		return EJsonType::Number != EJsonType::Boolean;
	}

	// EJsonType::Boolean is distinct from Array.
	bool Observe_Surface006_Nominal()
	{
		return EJsonType::Boolean != EJsonType::Array;
	}

	// EJsonType::Array is distinct from Object.
	bool Observe_Surface007_Nominal()
	{
		return EJsonType::Array != EJsonType::Object;
	}

	// EJsonType::Object is distinct from None.
	bool Observe_Surface008_Nominal()
	{
		return EJsonType::Object != EJsonType::None;
	}

	// ValueTypeToString maps None and String to their stable display names.
	bool Observe_ValueTypeToString_Nominal()
	{
		FString NoneText = Json::ValueTypeToString(EJsonType::None);
		FString StringText = Json::ValueTypeToString(EJsonType::String);
		return NoneText == "None" && StringText == "String" && StringText != NoneText;
	}

	void ExerciseExpectedFailure()
	{
		FJsonObject Parsed = Json::ParseString("{");
		FString Name = Parsed.GetStringField("Name");
	}
}
/** @end */

/**
 * @begin json-queries-01-expected-failure
 * @summary Observe JSON value type/null, array count/index, and object field getters. Each function returns the exact comparison for the C++ runner. (expected failure path).
 */
// int32 FJsonArray.Num() const; FJsonValue FJsonArray.GetValueAt(int32 Index) const;
// bool FJsonObject.IsValid() const; bool FJsonObject.HasField(const FString& FieldName) const;
// GetStringField/GetNumberField/GetBoolField/GetObjectField.
// Inputs: Empty value/array/object, object with Name/Score/Enabled/Child,
// array of two strings, missing field name, index 0.
// Expected observations: Empty value type is None and IsNull is false unless
// explicitly null. Num matches appended elements. GetValueAt(0) is a string.
// HasField is true/false accordingly.
// Boundary/ownership: Get*Field on a missing name is the diagnostic path.

namespace TS_Json_Queries_01
{
	bool Observe_GetType_Nominal()
	{
		FJsonValue Empty;
		FJsonArray Values;
		Values.AddString("First");
		FJsonValue First = Values.GetValueAt(0);
		return Empty.GetType() == EJsonType::None && First.GetType() == EJsonType::String;
	}

	bool Observe_IsNull_Nominal()
	{
		FJsonValue Empty;
		FJsonObject Root = Json::ParseString("{\"X\":null}");
		FJsonObjectFieldIterator It = Root.Iterator();
		It.Proceed();
		FJsonValue NullValue = It.GetValue();
		return !Empty.IsNull() && NullValue.IsNull();
	}

	bool Observe_Num_Nominal()
	{
		FJsonArray Empty;
		FJsonArray Values;
		Values.AddString("First");
		Values.AddString("Second");
		return Empty.Num() == 0 && Values.Num() == 2;
	}

	bool Observe_GetValueAt_Nominal()
	{
		FJsonArray Values;
		Values.AddString("First");
		FJsonValue First = Values.GetValueAt(0);
		FString Text;
		bool bGot = First.TryGetString(Text);
		return First.GetType() == EJsonType::String && bGot && Text == "First";
	}

	bool Observe_IsValid_Nominal()
	{
		FJsonObject Root;
		FJsonObject Parsed = Json::ParseString("{");
		return Root.IsValid() && !Parsed.IsValid();
	}

	bool Observe_HasField_Nominal()
	{
		FJsonObject Root;
		Root.SetStringField("Name", "Alice");
		return Root.HasField("Name") && !Root.HasField("Missing");
	}

	bool Observe_GetStringField_Nominal()
	{
		FJsonObject Root;
		Root.SetStringField("Name", "Alice");
		return Root.GetStringField("Name") == "Alice";
	}

	bool Observe_GetNumberField_Nominal()
	{
		FJsonObject Root;
		Root.SetNumberField("Score", 1337.0);
		return Root.GetNumberField("Score") == 1337.0;
	}

	bool Observe_GetBoolField_Nominal()
	{
		FJsonObject Root;
		Root.SetBoolField("Enabled", true);
		Root.SetBoolField("Disabled", false);
		return Root.GetBoolField("Enabled") && !Root.GetBoolField("Disabled");
	}

	bool Observe_GetObjectField_Nominal()
	{
		FJsonObject Root;
		FJsonObject Child = Root.CreateObjectField("Child");
		Child.SetStringField("Label", "Nested");
		FJsonObject Read = Root.GetObjectField("Child");
		return Read.IsValid() && Read.GetStringField("Label") == "Nested";
	}

	void ExerciseExpectedFailure()
	{
		FJsonObject Root;
		FString Missing = Root.GetStringField("Missing");
	}
}
/** @end */

/**
 * @begin logging-behavior-01-expected-failure
 * @summary Observe default-category Log/Error/Warning families and their Condition-gated If variants. Each function returns that the message text is unchanged after the void call. (expected failure path).
 */
// void LogDisplay(const FString& Text); void Error(const FString& Text);
// void Warning(const FString& Text); void LogIf(bool Condition, const FString& Text);
// void LogInfoIf(bool Condition, const FString& Text);
// void LogDisplayIf(bool Condition, const FString& Text);
// void ErrorIf(bool Condition, const FString& Text);
// void WarningIf(bool Condition, const FString& Text);
// Inputs: Text "nominal", empty text, Condition true and false.
// Expected observations: Ungated calls always emit. If variants emit only when
// Condition is true; the false path is a silent no-op. Text is not mutated.
// Boundary/ownership: Messages are copied into the log system. Error/Warning
// do not throw; Throw lives in the later behavior file.

namespace TS_Logging_Behavior_01
{
	bool Observe_Log_Nominal()
	{
		FString Text = "nominal";
		FString Empty;
		Log(Text);
		Log(Empty);
		return Text == "nominal" && Empty.Len() == 0;
	}

	bool Observe_LogInfo_Nominal()
	{
		FString Text = "nominal";
		FString Empty;
		LogInfo(Text);
		LogInfo(Empty);
		return Text == "nominal" && Empty.Len() == 0;
	}

	bool Observe_LogDisplay_Nominal()
	{
		FString Text = "nominal";
		FString Empty;
		LogDisplay(Text);
		LogDisplay(Empty);
		return Text == "nominal" && Empty.Len() == 0;
	}

	bool Observe_Error_Nominal()
	{
		FString Text = "nominal";
		Error(Text);
		return Text == "nominal";
	}

	bool Observe_Warning_Nominal()
	{
		FString Text = "nominal";
		Warning(Text);
		return Text == "nominal";
	}

	bool Observe_LogIf_Nominal()
	{
		FString Emitted = "nominal";
		FString Suppressed = "suppressed";
		LogIf(true, Emitted);
		LogIf(false, Suppressed);
		return Emitted == "nominal" && Suppressed == "suppressed";
	}

	bool Observe_LogInfoIf_Nominal()
	{
		FString Emitted = "nominal";
		FString Suppressed = "suppressed";
		LogInfoIf(true, Emitted);
		LogInfoIf(false, Suppressed);
		return Emitted == "nominal" && Suppressed == "suppressed";
	}

	bool Observe_LogDisplayIf_Nominal()
	{
		FString Emitted = "nominal";
		FString Suppressed = "suppressed";
		LogDisplayIf(true, Emitted);
		LogDisplayIf(false, Suppressed);
		return Emitted == "nominal" && Suppressed == "suppressed";
	}

	bool Observe_ErrorIf_Nominal()
	{
		FString Emitted = "nominal";
		FString Suppressed = "suppressed";
		ErrorIf(true, Emitted);
		ErrorIf(false, Suppressed);
		return Emitted == "nominal" && Suppressed == "suppressed";
	}

	bool Observe_WarningIf_Nominal()
	{
		FString Emitted = "nominal";
		FString Suppressed = "suppressed";
		WarningIf(true, Emitted);
		WarningIf(false, Suppressed);
		return Emitted == "nominal" && Suppressed == "suppressed";
	}

	void ExerciseExpectedFailure()
	{
		Error("expected default-category error diagnostic");
	}
}
/** @end */

/**
 * @begin logging-behavior-02-expected-failure
 * @summary Observe named-category Log/Error/Warning families and If variants. (expected failure path).
 */
// Each function returns that CategoryName and Text are unchanged after the
// void call.
// AS-facing API: void Log(const FName& CategoryName, const FString& Text);
// void LogInfo(const FName& CategoryName, const FString& Text);
// void LogDisplay(const FName& CategoryName, const FString& Text);
// void Error(const FName& CategoryName, const FString& Text);
// void Warning(const FName& CategoryName, const FString& Text);
// void LogIf(bool Condition, const FName& CategoryName, const FString& Text);
// void LogInfoIf(bool Condition, const FName& CategoryName, const FString& Text);
// void LogDisplayIf(bool Condition, const FName& CategoryName, const FString& Text);
// void ErrorIf(bool Condition, const FName& CategoryName, const FString& Text);
// void WarningIf(bool Condition, const FName& CategoryName, const FString& Text);
// Inputs: Category n"LogAngelscript", NAME_None as the empty-name boundary,
// Text "nominal", and Condition true/false.
// Expected observations: Named-category calls return. False If variants do
// not emit. NAME_None is accepted as a category boundary.
// Boundary/ownership: CategoryName is a copied FName. The log system owns the
// emitted message after the call.

namespace TS_Logging_Behavior_02
{
	bool Observe_Log_Nominal()
	{
		FName Category = n"LogAngelscript";
		FString Text = "nominal";
		Log(Category, Text);
		Log(NAME_None, "");
		return Category == n"LogAngelscript" && Text == "nominal";
	}

	bool Observe_LogInfo_Nominal()
	{
		FName Category = n"LogAngelscript";
		FString Text = "nominal";
		LogInfo(Category, Text);
		return Category == n"LogAngelscript" && Text == "nominal";
	}

	bool Observe_LogDisplay_Nominal()
	{
		FName Category = n"LogAngelscript";
		FString Text = "nominal";
		LogDisplay(Category, Text);
		return Category == n"LogAngelscript" && Text == "nominal";
	}

	bool Observe_Error_Nominal()
	{
		FName Category = n"LogAngelscript";
		FString Text = "nominal";
		Error(Category, Text);
		return Category == n"LogAngelscript" && Text == "nominal";
	}

	bool Observe_Warning_Nominal()
	{
		FName Category = n"LogAngelscript";
		FString Text = "nominal";
		Warning(Category, Text);
		return Category == n"LogAngelscript" && Text == "nominal";
	}

	bool Observe_LogIf_Nominal()
	{
		FName Category = n"LogAngelscript";
		FString Emitted = "nominal";
		FString Suppressed = "suppressed";
		LogIf(true, Category, Emitted);
		LogIf(false, Category, Suppressed);
		return Category == n"LogAngelscript" && Emitted == "nominal" && Suppressed == "suppressed";
	}

	bool Observe_LogInfoIf_Nominal()
	{
		FName Category = n"LogAngelscript";
		FString Emitted = "nominal";
		FString Suppressed = "suppressed";
		LogInfoIf(true, Category, Emitted);
		LogInfoIf(false, Category, Suppressed);
		return Category == n"LogAngelscript" && Emitted == "nominal" && Suppressed == "suppressed";
	}

	bool Observe_LogDisplayIf_Nominal()
	{
		FName Category = n"LogAngelscript";
		FString Emitted = "nominal";
		FString Suppressed = "suppressed";
		LogDisplayIf(true, Category, Emitted);
		LogDisplayIf(false, Category, Suppressed);
		return Category == n"LogAngelscript" && Emitted == "nominal" && Suppressed == "suppressed";
	}

	bool Observe_ErrorIf_Nominal()
	{
		FName Category = n"LogAngelscript";
		FString Emitted = "nominal";
		FString Suppressed = "suppressed";
		ErrorIf(true, Category, Emitted);
		ErrorIf(false, Category, Suppressed);
		return Category == n"LogAngelscript" && Emitted == "nominal" && Suppressed == "suppressed";
	}

	bool Observe_WarningIf_Nominal()
	{
		FName Category = n"LogAngelscript";
		FString Emitted = "nominal";
		FString Suppressed = "suppressed";
		WarningIf(true, Category, Emitted);
		WarningIf(false, Category, Suppressed);
		return Category == n"LogAngelscript" && Emitted == "nominal" && Suppressed == "suppressed";
	}

	void ExerciseExpectedFailure()
	{
		Error(n"LogAngelscript", "expected named-category error diagnostic");
	}
}
/** @end */

/**
 * @begin logging-behavior-03-expected-failure
 * @summary Observe Throw and ThrowIf, keeping the actual exception on the void ThrowIf(bool Condition, const FString& Text); empty text as a boundary message, and Condition true only inside ExerciseExpectedFailure. (expected failure path).
 */
// messages remain independent FString values.
// Boundary/ownership: Throw raises an AngelScript exception with Text. The
// script does not continue after a successful Throw.

namespace TS_Logging_Behavior_03
{
	bool Observe_Throw_Nominal()
	{
		FString Prepared = "expected logging throw";
		return Prepared == "expected logging throw" && Prepared.Len() > 0;
	}

	bool Observe_ThrowIf_Nominal()
	{
		FString Suppressed = "suppressed throw";
		ThrowIf(false, Suppressed);
		ThrowIf(false, "");
		return Suppressed == "suppressed throw";
	}

	void ExerciseExpectedFailure()
	{
		Throw("expected logging throw");
	}
}
/** @end */

/**
 * @begin logging-namespace-and-global-functions-01-expected-failure
 * @summary Observe world/on-screen print helpers, including default-argument omission and null WorldContext. Each function returns that Text is unchanged after the void call. (expected failure path).
 */
// void PrintFromObject(const UObject WorldContextObject, const FString& Text, float32 Duration = 0.f, FLinearColor Color = FLinearColor::LucBlue);
// void PrintToScreen(const FString& Text, float32 Duration = 0.f, FLinearColor Color = FLinearColor::LucBlue);
// void PrintDirectToScreen(const FString& Text, float32 Duration = 5.f, FLinearColor Color = FLinearColor::LucBlue);
// void DrawDebugStringFromObject(const UObject WorldContextObject, const FVector& TextLocation, const FString& Text, float32 Duration = 5.f, FLinearColor Color = FLinearColor::White);
// void PrintWarning(const FString& Text, float32 Duration = 8.f, FLinearColor Color = FLinearColor::Yellow);
// void PrintError(const FString& Text, float32 Duration = 8.f, FLinearColor Color = FLinearColor::Red);
// Inputs: Text "nominal", empty text, Duration 0 and default omission, colors
// LucBlue/White/Yellow/Red, a null WorldContextObject, and ZeroVector location.
// Expected observations: Each void call returns; empty text is still accepted.
// Null WorldContext is the diagnostic boundary for FromObject helpers.
// Boundary/ownership: These helpers do not retain Text. WorldContext is
// borrowed to resolve the world and is not owned by the print call.

namespace TS_Logging_NamespaceAndGlobalFunctions_01
{
	bool Observe_Print_Nominal()
	{
		FString Text = "nominal";
		FString Empty;
		Print(Text);
		Print(Text, 0.0);
		Print(Text, 5.0, FLinearColor::LucBlue);
		Print(Empty);
		return Text == "nominal" && Empty.Len() == 0;
	}

	bool Observe_PrintFromObject_Nominal()
	{
		UObject Context = nullptr;
		FString Text = "nominal";
		PrintFromObject(Context, Text);
		PrintFromObject(Context, Text, 0.0, FLinearColor::LucBlue);
		return Context is null && Text == "nominal";
	}

	bool Observe_PrintToScreen_Nominal()
	{
		FString Text = "nominal";
		FString Empty;
		PrintToScreen(Text);
		PrintToScreen(Text, 0.0, FLinearColor::LucBlue);
		PrintToScreen(Empty);
		return Text == "nominal" && Empty.Len() == 0;
	}

	bool Observe_PrintDirectToScreen_Nominal()
	{
		FString Text = "nominal";
		PrintDirectToScreen(Text);
		PrintDirectToScreen(Text, 5.0, FLinearColor::LucBlue);
		return Text == "nominal";
	}

	bool Observe_DrawDebugStringFromObject_Nominal()
	{
		UObject Context = nullptr;
		FVector Location = FVector::ZeroVector;
		FString Text = "nominal";
		DrawDebugStringFromObject(Context, Location, Text);
		DrawDebugStringFromObject(Context, Location, Text, 5.0, FLinearColor::White);
		return Context is null && Location.Equals(FVector::ZeroVector) && Text == "nominal";
	}

	bool Observe_PrintWarning_Nominal()
	{
		FString Text = "nominal";
		PrintWarning(Text);
		PrintWarning(Text, 8.0, FLinearColor::Yellow);
		return Text == "nominal";
	}

	bool Observe_PrintError_Nominal()
	{
		FString Text = "nominal";
		PrintError(Text);
		PrintError(Text, 8.0, FLinearColor::Red);
		return Text == "nominal";
	}

	void ExerciseExpectedFailure()
	{
		PrintError("expected print-error diagnostic");
	}
}
/** @end */

/**
 * @begin system-timers-mutation-and-lifecycle-01-expected-failure
 * @summary Observe System::SetTimer registration and ClearAndInvalidateTimerHandle writeback, including default looping omission and cleanup. Each function returns the exact comparison for the C++ runner. (expected failure path).
 */
// const FName& FunctionName, float32 Time, bool bLooping = false);
// void System::ClearAndInvalidateTimerHandle(FTimerHandle& Handle);
// Inputs: UTSSystemTimersMutationHost as the reflected object, n"NoopTimerCallback"
// as the parameterless function, Time 0.25 with bLooping omitted, Time 0.5 with
// bLooping true, a repeated SetTimer on the same host, and the returned handle
// passed by reference into ClearAndInvalidateTimerHandle.
// Expected observations: SetTimer returns a handle that is not paused while
// active. Clearing the handle makes a later IsTimerPausedHandle read report
// false. A second SetTimer replaces the previous schedule for that function.
// Boundary/ownership: FunctionName must be a parameterless UFUNCTION on Object.
// ClearAndInvalidateTimerHandle mutates Handle to the invalid state. The host
// object is borrowed by the world timer manager until cleared.

UCLASS()
class UTSSystemTimersMutationHost : UObject
{
	UFUNCTION()
	void NoopTimerCallback()
	{
	}

	UFUNCTION()
	void ParameterCallback(int Value)
	{
	}
}

namespace TS_SystemTimers_MutationAndLifecycle_01
{
	bool Observe_SetTimer_Nominal()
	{
		UTSSystemTimersMutationHost Host;
		FTimerHandle SingleShot = System::SetTimer(Host, n"NoopTimerCallback", 0.25);
		bool bSingleShotActive = !System::IsTimerPausedHandle(SingleShot);
		FTimerHandle Looping = System::SetTimer(Host, n"NoopTimerCallback", 0.5, true);
		bool bLoopingActive = !System::IsTimerPausedHandle(Looping);
		FTimerHandle Repeated = System::SetTimer(Host, n"NoopTimerCallback", 0.5, true);
		bool bRepeatedActive = !System::IsTimerPausedHandle(Repeated);
		System::ClearAndInvalidateTimerHandle(SingleShot);
		System::ClearAndInvalidateTimerHandle(Looping);
		System::ClearAndInvalidateTimerHandle(Repeated);
		return bSingleShotActive && bLoopingActive && bRepeatedActive;
	}

	bool Observe_ClearAndInvalidateTimerHandle_Nominal()
	{
		UTSSystemTimersMutationHost Host;
		FTimerHandle Handle = System::SetTimer(Host, n"NoopTimerCallback", 0.5, true);
		bool bBeforeClearPaused = System::IsTimerPausedHandle(Handle);
		System::ClearAndInvalidateTimerHandle(Handle);
		bool bAfterClearPaused = System::IsTimerPausedHandle(Handle);
		System::ClearAndInvalidateTimerHandle(Handle);
		bool bRepeatedClearPaused = System::IsTimerPausedHandle(Handle);
		FTimerHandle Empty;
		System::ClearAndInvalidateTimerHandle(Empty);
		return !bBeforeClearPaused && !bAfterClearPaused && !bRepeatedClearPaused;
	}

	void ExerciseExpectedFailure()
	{
		UTSSystemTimersMutationHost Host;
		FTimerHandle Invalid = System::SetTimer(Host, n"ParameterCallback", 0.1);
		System::ClearAndInvalidateTimerHandle(Invalid);
	}
}
/** @end */

/**
 * @begin u-asset-manager-mutation-and-lifecycle-01-expected-failure
 * @summary Observe asynchronous primary-asset load requests, including default callback omission and invalid callback names. (expected failure path).
 */
// const TArray<FName>& LoadBundles, int32 Priority = 0,
// UObject OptionalCallbackObject = nullptr,
// FName OptionalFinishedCallbackFunctionName = NAME_None,
// FName OptionalCanceledCallbackName = NAME_None);
// AssetManager.LoadPrimaryAssets(const TArray<FPrimaryAssetId>& AssetsToLoad,
// const TArray<FName>& LoadBundles, int32 Priority = 0,
// UObject OptionalCallbackObject = nullptr,
// FName OptionalFinishedCallbackFunctionName = NAME_None,
// FName OptionalCanceledCallbackName = NAME_None);
// Inputs: UAssetManager::Get(), FPrimaryAssetId("Weapon:Sword"), bundle
// n"Bundle", Priority 0 and 1, a UTSAssetManagerLoadReceiver with
// OnLoadFinished/OnLoadCanceled, default callback omission, and n"DoesNotExist"
// as the diagnostic callback name.
// Expected observations: Valid-looking loads return without throwing. Repeating
// the request is accepted. Default callback names skip binding. Missing
// callback UFUNCTION names are the expected-diagnostic path.
// Boundary/ownership: LoadBundles are copied. OptionalCallbackObject is
// borrowed; the manager does not take outer ownership of it. Null
// AssetManager is setup failure.

UCLASS()
class UTSAssetManagerLoadReceiver : UObject
{
	UPROPERTY()
	int FinishedCount = 0;

	UPROPERTY()
	int CanceledCount = 0;

	UFUNCTION()
	void OnLoadFinished()
	{
		FinishedCount += 1;
	}

	UFUNCTION()
	void OnLoadCanceled()
	{
		CanceledCount += 1;
	}
}

namespace TS_UAssetManager_MutationAndLifecycle_01
{
	bool Observe_LoadPrimaryAsset_Nominal()
	{
		UAssetManager AssetManager = UAssetManager::Get();
		if (AssetManager is null)
		{
			throw("TS_UAssetManager_MutationAndLifecycle_01 setup: required AssetManager is null");
		}
		FPrimaryAssetId AssetToLoad("Weapon:Sword");
		TArray<FName> LoadBundles;
		LoadBundles.Add(n"Bundle");
		UTSAssetManagerLoadReceiver Receiver = Cast<UTSAssetManagerLoadReceiver>(
			NewObject(GetTransientPackage(), UTSAssetManagerLoadReceiver::StaticClass(), n"TSAssetManagerLoadReceiver", true));
		if (Receiver is null)
		{
			throw("TS_UAssetManager_MutationAndLifecycle_01 setup: required Receiver is null");
		}

		AssetManager.LoadPrimaryAsset(AssetToLoad, LoadBundles);
		AssetManager.LoadPrimaryAsset(AssetToLoad, LoadBundles, 0);
		AssetManager.LoadPrimaryAsset(AssetToLoad, LoadBundles, 1, Receiver, n"OnLoadFinished", n"OnLoadCanceled");
		AssetManager.LoadPrimaryAsset(AssetToLoad, LoadBundles, 0, Receiver, NAME_None, NAME_None);
		return AssetManager == UAssetManager::Get() && Receiver.FinishedCount == 0 && Receiver.CanceledCount == 0;
	}

	bool Observe_LoadPrimaryAssets_Nominal()
	{
		UAssetManager AssetManager = UAssetManager::Get();
		if (AssetManager is null)
		{
			throw("TS_UAssetManager_MutationAndLifecycle_01 setup: required AssetManager is null");
		}
		TArray<FPrimaryAssetId> AssetsToLoad;
		AssetsToLoad.Add(FPrimaryAssetId("Weapon:Sword"));
		AssetsToLoad.Add(FPrimaryAssetId("Weapon:Axe"));
		TArray<FName> LoadBundles;
		LoadBundles.Add(n"Bundle");
		TArray<FPrimaryAssetId> EmptyAssets;
		TArray<FName> EmptyBundles;
		UTSAssetManagerLoadReceiver Receiver = Cast<UTSAssetManagerLoadReceiver>(
			NewObject(GetTransientPackage(), UTSAssetManagerLoadReceiver::StaticClass(), n"TSAssetManagerLoadReceiverList", true));
		if (Receiver is null)
		{
			throw("TS_UAssetManager_MutationAndLifecycle_01 setup: required Receiver is null");
		}

		AssetManager.LoadPrimaryAssets(AssetsToLoad, LoadBundles);
		AssetManager.LoadPrimaryAssets(EmptyAssets, EmptyBundles, 0);
		AssetManager.LoadPrimaryAssets(AssetsToLoad, LoadBundles, 1, Receiver, n"OnLoadFinished", n"OnLoadCanceled");
		return AssetManager == UAssetManager::Get() && Receiver.FinishedCount == 0 && Receiver.CanceledCount == 0;
	}

	void ExerciseExpectedFailure()
	{
		UAssetManager AssetManager = UAssetManager::Get();
		FPrimaryAssetId AssetToLoad("Weapon:Sword");
		TArray<FName> LoadBundles;
		LoadBundles.Add(n"Bundle");
		UTSAssetManagerLoadReceiver Receiver = Cast<UTSAssetManagerLoadReceiver>(
			NewObject(GetTransientPackage(), UTSAssetManagerLoadReceiver::StaticClass(), n"TSAssetManagerLoadReceiverInvalid", true));
		AssetManager.LoadPrimaryAsset(AssetToLoad, LoadBundles, 0, Receiver, n"DoesNotExist", n"DoesNotExist");
		TArray<FPrimaryAssetId> AssetsToLoad;
		AssetsToLoad.Add(AssetToLoad);
		AssetManager.LoadPrimaryAssets(AssetsToLoad, LoadBundles, 0, Receiver, n"DoesNotExist", n"DoesNotExist");
		FPrimaryAssetId InvalidId;
		TArray<FName> EmptyBundles;
		AssetManager.LoadPrimaryAsset(InvalidId, EmptyBundles);
	}
}
/** @end */

/**
 * @begin u-collision-profile-conversion-and-formatting-01-expected-failure
 * @summary Observe UCollisionProfile conversions among collision channels, object-query types, and trace-query types, including a bad index. (expected failure path).
 */
// EObjectTypeQuery UCollisionProfile::ConvertToObjectType(ECollisionChannel CollisionChannel);
// ETraceTypeQuery UCollisionProfile::ConvertToTraceType(ECollisionChannel CollisionChannel);
// Inputs: ECollisionChannel::WorldStatic, ECollisionChannel::WorldDynamic,
// ECollisionChannel::Visibility, ECollisionChannel::Camera, TraceType true/false,
// and index -1 as the invalid specifier.
// Expected observations: ConvertToObjectType(WorldStatic) round-trips through
// ConvertToCollisionChannel(false, Index). ConvertToTraceType(Visibility)
// round-trips through ConvertToCollisionChannel(true, Index). Camera and
// WorldDynamic remain distinct from those sources.
// Boundary/ownership: Enumerator names come from the active profile, not ECC_
// prefixes. The profile singleton owns the mapping. Invalid Index is the
// expected-failure path.

namespace TS_UCollisionProfile_ConversionAndFormatting_01
{
	bool Observe_ConvertToCollisionChannel_Nominal()
	{
		EObjectTypeQuery WorldStaticObject = UCollisionProfile::ConvertToObjectType(ECollisionChannel::WorldStatic);
		ECollisionChannel FromObject = UCollisionProfile::ConvertToCollisionChannel(false, int32(WorldStaticObject));
		ETraceTypeQuery VisibilityTrace = UCollisionProfile::ConvertToTraceType(ECollisionChannel::Visibility);
		ECollisionChannel FromTrace = UCollisionProfile::ConvertToCollisionChannel(true, int32(VisibilityTrace));
		ECollisionChannel ZeroIndexObject = UCollisionProfile::ConvertToCollisionChannel(false, 0);
		return FromObject == ECollisionChannel::WorldStatic &&
			FromTrace == ECollisionChannel::Visibility &&
			ZeroIndexObject == ECollisionChannel::WorldStatic;
	}

	bool Observe_ConvertToObjectType_Nominal()
	{
		EObjectTypeQuery WorldStatic = UCollisionProfile::ConvertToObjectType(ECollisionChannel::WorldStatic);
		EObjectTypeQuery WorldDynamic = UCollisionProfile::ConvertToObjectType(ECollisionChannel::WorldDynamic);
		return WorldStatic != WorldDynamic && WorldStatic == EObjectTypeQuery::WorldStatic;
	}

	bool Observe_ConvertToTraceType_Nominal()
	{
		ETraceTypeQuery Visibility = UCollisionProfile::ConvertToTraceType(ECollisionChannel::Visibility);
		ETraceTypeQuery Camera = UCollisionProfile::ConvertToTraceType(ECollisionChannel::Camera);
		return Visibility != Camera && Visibility == ETraceTypeQuery::Visibility;
	}

	void ExerciseExpectedFailure()
	{
		ECollisionChannel Invalid = UCollisionProfile::ConvertToCollisionChannel(true, -1);
	}
}
/** @end */

/**
 * @begin u-data-table-queries-01-expected-failure
 * @summary Observe UDataTable row-name listing, wildcard row copy, and row/category handle resolution. (expected failure path).
 */
// Runner owns the Table fixture, including RowStruct matching FTSDataTableRow.
// Null Table is setup failure.
// AS-facing API: TArray<FName> Names = DataTable.GetRowNames() const;
// bool bFound = DataTable.FindRow(FName RowName, ?&out OutRow) const;
// DataTable.GetAllRows(?& OutArray) const;
// bool bNull = RowHandle.IsNull() const;
// bool bFound = RowHandle.GetRow(?&out OutRow) const;
// bool bNull = CategoryHandle.IsNull() const;
// TArray<FName> Names = CategoryHandle.GetRowNames() const;
// bool bFound = CategoryHandle.GetRow(FName RowName, ?&out OutRow) const;
// CategoryHandle.GetRows(?& OutArray) const;
// Inputs: Runner-owned UDataTable, FTSDataTableRow Alpha with Category n"Enemy",
// empty table state, n"Alpha" vs n"Missing", default-null handles, and
// TArray<FVector> as the type-mismatch diagnostic.
// Expected observations: Empty GetRowNames is empty. FindRow of a missing
// name returns false and leaves OutRow unchanged. Null handles report IsNull
// true and GetRow false. Category GetRowNames of a null handle is empty.
// FindRow of n"Alpha" after AddRow writes Count 2 and Label "Alpha".
// Boundary/ownership: OutRow/OutArray are caller-owned writebacks whose
// element type must match RowStruct. GetAllRows with TArray<FVector> is the
// type-mismatch diagnostic path. SetupOwner=Runner.

USTRUCT()
struct FTSDataTableRow
{
	UPROPERTY()
	FName Category = NAME_None;

	UPROPERTY()
	int Count = 0;

	UPROPERTY()
	FString Label;
}

namespace TS_UDataTable_Queries_01
{
	bool Observe_GetRowNames_Nominal(UDataTable Table)
	{
		if (Table is null)
		{
			throw("TS_UDataTable_Queries_01 setup: required Table is null");
		}
		Table.EmptyTable();
		TArray<FName> EmptyNames = Table.GetRowNames();

		FTSDataTableRow Alpha;
		Alpha.Category = n"Enemy";
		Alpha.Count = 2;
		Alpha.Label = "Alpha";
		Table.AddRow(n"Alpha", Alpha);
		TArray<FName> Names = Table.GetRowNames();

		FDataTableCategoryHandle NullCategoryHandle;
		TArray<FName> NullCategoryNames = NullCategoryHandle.GetRowNames();
		FDataTableCategoryHandle CategoryHandle;
		CategoryHandle.DataTable = Table;
		CategoryHandle.ColumnName = n"Category";
		CategoryHandle.RowContents = n"Enemy";
		TArray<FName> CategoryNames = CategoryHandle.GetRowNames();

		return EmptyNames.Num() == 0 &&
			Names.Contains(n"Alpha") &&
			NullCategoryNames.Num() == 0 &&
			CategoryNames.Contains(n"Alpha");
	}

	bool Observe_FindRow_Nominal(UDataTable Table)
	{
		if (Table is null)
		{
			throw("TS_UDataTable_Queries_01 setup: required Table is null");
		}
		Table.EmptyTable();
		FTSDataTableRow Alpha;
		Alpha.Category = n"Enemy";
		Alpha.Count = 2;
		Alpha.Label = "Alpha";
		Table.AddRow(n"Alpha", Alpha);

		FTSDataTableRow Found;
		Found.Category = n"Sentinel";
		Found.Count = -99;
		Found.Label = "Sentinel";
		bool bFound = Table.FindRow(n"Alpha", Found);

		FTSDataTableRow Missing;
		Missing.Category = n"Sentinel";
		Missing.Count = -99;
		Missing.Label = "Sentinel";
		bool bMissing = Table.FindRow(n"Missing", Missing);

		return bFound &&
			Found.Category == n"Enemy" &&
			Found.Count == 2 &&
			Found.Label == "Alpha" &&
			!bMissing &&
			Missing.Count == -99 &&
			Missing.Label == "Sentinel";
	}

	bool Observe_GetAllRows_Nominal(UDataTable Table)
	{
		if (Table is null)
		{
			throw("TS_UDataTable_Queries_01 setup: required Table is null");
		}
		Table.EmptyTable();
		FTSDataTableRow Alpha;
		Alpha.Category = n"Enemy";
		Alpha.Count = 2;
		Alpha.Label = "Alpha";
		Table.AddRow(n"Alpha", Alpha);

		TArray<FTSDataTableRow> OutArray;
		FTSDataTableRow Sentinel;
		Sentinel.Category = n"Sentinel";
		Sentinel.Count = -99;
		Sentinel.Label = "Sentinel";
		OutArray.Add(Sentinel);
		int32 Before = OutArray.Num();
		Table.GetAllRows(OutArray);
		return Before == 1 &&
			OutArray.Num() == 2 &&
			OutArray[0].Label == "Sentinel" &&
			OutArray[1].Label == "Alpha" &&
			OutArray[1].Count == 2;
	}

	bool Observe_IsNull_Nominal(UDataTable Table)
	{
		if (Table is null)
		{
			throw("TS_UDataTable_Queries_01 setup: required Table is null");
		}
		FDataTableRowHandle RowHandle;
		bool bDefaultRowNull = RowHandle.IsNull();
		RowHandle.DataTable = Table;
		RowHandle.RowName = n"Alpha";
		bool bFilledRowNull = RowHandle.IsNull();

		FDataTableCategoryHandle CategoryHandle;
		bool bDefaultCategoryNull = CategoryHandle.IsNull();
		CategoryHandle.DataTable = Table;
		CategoryHandle.ColumnName = n"Category";
		CategoryHandle.RowContents = n"Enemy";
		bool bFilledCategoryNull = CategoryHandle.IsNull();

		return bDefaultRowNull && !bFilledRowNull && bDefaultCategoryNull && !bFilledCategoryNull;
	}

	bool Observe_GetRow_Nominal(UDataTable Table)
	{
		if (Table is null)
		{
			throw("TS_UDataTable_Queries_01 setup: required Table is null");
		}
		Table.EmptyTable();
		FTSDataTableRow Alpha;
		Alpha.Category = n"Enemy";
		Alpha.Count = 2;
		Alpha.Label = "Alpha";
		Table.AddRow(n"Alpha", Alpha);

		FDataTableRowHandle RowHandle;
		FTSDataTableRow NullHandleOut;
		NullHandleOut.Count = -99;
		NullHandleOut.Label = "Sentinel";
		bool bNullHandleFound = RowHandle.GetRow(NullHandleOut);

		RowHandle.DataTable = Table;
		RowHandle.RowName = n"Alpha";
		FTSDataTableRow FromHandle;
		bool bHandleFound = RowHandle.GetRow(FromHandle);

		FDataTableCategoryHandle CategoryHandle;
		FTSDataTableRow NullCategoryOut;
		NullCategoryOut.Count = -99;
		bool bNullCategoryFound = CategoryHandle.GetRow(n"Alpha", NullCategoryOut);
		CategoryHandle.DataTable = Table;
		CategoryHandle.ColumnName = n"Category";
		CategoryHandle.RowContents = n"Enemy";
		FTSDataTableRow FromCategory;
		bool bCategoryFound = CategoryHandle.GetRow(n"Alpha", FromCategory);
		bool bCategoryMissing = CategoryHandle.GetRow(n"Missing", FromCategory);

		return !bNullHandleFound &&
			NullHandleOut.Count == -99 &&
			!bNullCategoryFound &&
			bHandleFound &&
			FromHandle.Label == "Alpha" &&
			bCategoryFound &&
			FromCategory.Count == 2 &&
			!bCategoryMissing;
	}

	bool Observe_GetRows_Nominal(UDataTable Table)
	{
		if (Table is null)
		{
			throw("TS_UDataTable_Queries_01 setup: required Table is null");
		}
		Table.EmptyTable();
		FTSDataTableRow Alpha;
		Alpha.Category = n"Enemy";
		Alpha.Count = 2;
		Alpha.Label = "Alpha";
		Table.AddRow(n"Alpha", Alpha);

		FDataTableCategoryHandle NullHandle;
		TArray<FTSDataTableRow> NullRows;
		FTSDataTableRow Sentinel;
		Sentinel.Label = "Sentinel";
		NullRows.Add(Sentinel);
		NullHandle.GetRows(NullRows);

		FDataTableCategoryHandle CategoryHandle;
		CategoryHandle.DataTable = Table;
		CategoryHandle.ColumnName = n"Category";
		CategoryHandle.RowContents = n"Enemy";
		TArray<FTSDataTableRow> OutArray;
		OutArray.Add(Sentinel);
		CategoryHandle.GetRows(OutArray);

		return NullRows.Num() == 1 &&
			NullRows[0].Label == "Sentinel" &&
			OutArray.Num() == 2 &&
			OutArray[0].Label == "Sentinel" &&
			OutArray[1].Label == "Alpha";
	}

	void ExerciseExpectedFailure()
	{
		UDataTable Table = Cast<UDataTable>(
			NewObject(GetTransientPackage(), UDataTable::StaticClass(), n"TSDataTableWrongArray", true));
		TArray<FVector> WrongRows;
		FVector Seed;
		Seed.X = 1.0;
		Seed.Y = 2.0;
		Seed.Z = 3.0;
		WrongRows.Add(Seed);
		Table.GetAllRows(WrongRows);
	}
}
/** @end */

/**
 * @begin u-enhanced-input-component-mutation-and-lifecycle-01-expected-failure
 * @summary Observe enhanced-input editor-fire flags, clear helpers, and index/handle removal, including repeated clears and empty-index results. (expected failure path).
 */
// Runner owns the Component fixture. Null Component is setup failure.
// AS-facing API: void UEnhancedInputComponent.SetShouldFireDelegatesInEditor(const bool bInNewValue);
// void UEnhancedInputComponent.ClearActionEventBindings();
// void UEnhancedInputComponent.ClearActionValueBindings();
// void UEnhancedInputComponent.ClearDebugKeyBindings();
// void UEnhancedInputComponent.ClearActionBindings();
// void UEnhancedInputComponent.ClearBindingsForObject(UObject InOwner);
// bool UEnhancedInputComponent.RemoveActionEventBinding(const int32 BindingIndex);
// bool UEnhancedInputComponent.RemoveDebugKeyBinding(const int32 BindingIndex);
// bool UEnhancedInputComponent.RemoveActionValueBinding(const int32 BindingIndex);
// bool UEnhancedInputComponent.RemoveBindingByHandle(const uint32 BindingIndex);
// Inputs: A host object with OnAction/OnDebug, one UInputAction, seeded
// BindAction/BindActionValue/BindDebugKey state, bInNewValue true then false,
// BindingIndex 0 as first valid, BindingIndex -1 as empty/invalid, and the
// numeric handle from GetHandle after BindAction.
// Expected observations: SetShouldFireDelegatesInEditor is visible through
// ShouldFireDelegatesInEditor. Clears drop HasBindings to false. Remove by
// valid index or handle returns true once and false on the empty follow-up.
// Boundary/ownership: BindingIndex is an array index except RemoveBindingByHandle
// which takes the registered handle value. Delegates stay owned by the host
// object; clears do not destroy the host. SetupOwner=Runner.

UCLASS()
class UTSEnhancedInputMutationHost : UObject
{
	UFUNCTION()
	void OnAction(FInputActionValue ActionValue, float32 ElapsedTime, float32 TriggeredTime, const UInputAction SourceAction)
	{
	}

	UFUNCTION()
	void OnDebug(FKey Key, FInputActionValue ActionValue)
	{
	}
}

namespace TS_UEnhancedInputComponent_MutationAndLifecycle_01
{
	bool Observe_SetShouldFireDelegatesInEditor_Nominal(UEnhancedInputComponent Component)
	{
		if (Component is null)
		{
			throw("TS_UEnhancedInputComponent_MutationAndLifecycle_01 setup: required Component is null");
		}
		bool bDefault = Component.ShouldFireDelegatesInEditor();
		Component.SetShouldFireDelegatesInEditor(true);
		bool bEnabled = Component.ShouldFireDelegatesInEditor();
		Component.SetShouldFireDelegatesInEditor(true);
		bool bRepeated = Component.ShouldFireDelegatesInEditor();
		Component.SetShouldFireDelegatesInEditor(false);
		bool bDisabled = Component.ShouldFireDelegatesInEditor();
		Component.SetShouldFireDelegatesInEditor(bDefault);
		return bEnabled && bRepeated && !bDisabled;
	}

	bool Observe_ClearActionEventBindings_Nominal(UEnhancedInputComponent Component)
	{
		if (Component is null)
		{
			throw("TS_UEnhancedInputComponent_MutationAndLifecycle_01 setup: required Component is null");
		}
		UTSEnhancedInputMutationHost Host;
		UInputAction Action = Cast<UInputAction>(NewObject(Host, UInputAction::StaticClass(), n"TestSource.EnhancedInput.ClearEventsAction", true));
		if (Action is null)
		{
			throw("TS_UEnhancedInputComponent_MutationAndLifecycle_01 setup: required Action is null");
		}
		FEnhancedInputActionHandlerDynamicSignature Delegate;
		Delegate.BindUFunction(Host, n"OnAction");
		Component.ClearActionBindings();
		Component.ClearDebugKeyBindings();
		Component.BindAction(Action, ETriggerEvent::Triggered, Delegate);
		bool bBefore = Component.HasBindings();
		Component.ClearActionEventBindings();
		bool bAfter = Component.HasBindings();
		Component.ClearActionEventBindings();
		return bBefore && !bAfter && !Component.HasBindings();
	}

	bool Observe_ClearActionValueBindings_Nominal(UEnhancedInputComponent Component)
	{
		if (Component is null)
		{
			throw("TS_UEnhancedInputComponent_MutationAndLifecycle_01 setup: required Component is null");
		}
		UTSEnhancedInputMutationHost Host;
		UInputAction Action = Cast<UInputAction>(NewObject(Host, UInputAction::StaticClass(), n"TestSource.EnhancedInput.ClearValuesAction", true));
		if (Action is null)
		{
			throw("TS_UEnhancedInputComponent_MutationAndLifecycle_01 setup: required Action is null");
		}
		Component.ClearActionBindings();
		Component.ClearDebugKeyBindings();
		Component.BindActionValue(Action);
		bool bBefore = Component.HasBindings();
		Component.ClearActionValueBindings();
		bool bAfter = Component.HasBindings();
		Component.ClearActionValueBindings();
		return bBefore && !bAfter;
	}

	bool Observe_ClearDebugKeyBindings_Nominal(UEnhancedInputComponent Component)
	{
		if (Component is null)
		{
			throw("TS_UEnhancedInputComponent_MutationAndLifecycle_01 setup: required Component is null");
		}
		UTSEnhancedInputMutationHost Host;
		FInputDebugKeyHandlerDynamicSignature Delegate;
		Delegate.BindUFunction(Host, n"OnDebug");
		Component.ClearActionBindings();
		Component.ClearDebugKeyBindings();
		Component.BindDebugKey(FInputChord(EKeys::SpaceBar), EInputEvent::IE_Pressed, Delegate);
		bool bBefore = Component.HasBindings();
		Component.ClearDebugKeyBindings();
		bool bAfter = Component.HasBindings();
		Component.ClearDebugKeyBindings();
		return bBefore && !bAfter;
	}

	bool Observe_ClearActionBindings_Nominal(UEnhancedInputComponent Component)
	{
		if (Component is null)
		{
			throw("TS_UEnhancedInputComponent_MutationAndLifecycle_01 setup: required Component is null");
		}
		UTSEnhancedInputMutationHost Host;
		UInputAction Action = Cast<UInputAction>(NewObject(Host, UInputAction::StaticClass(), n"TestSource.EnhancedInput.ClearActionsAction", true));
		if (Action is null)
		{
			throw("TS_UEnhancedInputComponent_MutationAndLifecycle_01 setup: required Action is null");
		}
		FEnhancedInputActionHandlerDynamicSignature Delegate;
		Delegate.BindUFunction(Host, n"OnAction");
		Component.ClearActionBindings();
		Component.ClearDebugKeyBindings();
		Component.BindAction(Action, ETriggerEvent::Started, Delegate);
		Component.BindActionValue(Action);
		bool bBefore = Component.HasBindings();
		Component.ClearActionBindings();
		bool bAfter = Component.HasBindings();
		Component.ClearActionBindings();
		return bBefore && !bAfter;
	}

	bool Observe_ClearBindingsForObject_Nominal(UEnhancedInputComponent Component)
	{
		if (Component is null)
		{
			throw("TS_UEnhancedInputComponent_MutationAndLifecycle_01 setup: required Component is null");
		}
		UTSEnhancedInputMutationHost Host;
		UInputAction Action = Cast<UInputAction>(NewObject(Host, UInputAction::StaticClass(), n"TestSource.EnhancedInput.ClearForObjectAction", true));
		if (Action is null)
		{
			throw("TS_UEnhancedInputComponent_MutationAndLifecycle_01 setup: required Action is null");
		}
		FEnhancedInputActionHandlerDynamicSignature Delegate;
		Delegate.BindUFunction(Host, n"OnAction");
		Component.ClearActionBindings();
		Component.ClearDebugKeyBindings();
		Component.BindAction(Action, ETriggerEvent::Triggered, Delegate);
		bool bBefore = Component.HasBindings();
		UObject NullOwner = nullptr;
		Component.ClearBindingsForObject(NullOwner);
		bool bAfterNull = Component.HasBindings();
		Component.ClearBindingsForObject(Host);
		bool bAfterHost = Component.HasBindings();
		Component.ClearBindingsForObject(Host);
		return bBefore && bAfterNull && !bAfterHost;
	}

	bool Observe_RemoveActionEventBinding_Nominal(UEnhancedInputComponent Component)
	{
		if (Component is null)
		{
			throw("TS_UEnhancedInputComponent_MutationAndLifecycle_01 setup: required Component is null");
		}
		UTSEnhancedInputMutationHost Host;
		UInputAction Action = Cast<UInputAction>(NewObject(Host, UInputAction::StaticClass(), n"TestSource.EnhancedInput.RemoveEventAction", true));
		if (Action is null)
		{
			throw("TS_UEnhancedInputComponent_MutationAndLifecycle_01 setup: required Action is null");
		}
		FEnhancedInputActionHandlerDynamicSignature Delegate;
		Delegate.BindUFunction(Host, n"OnAction");
		Component.ClearActionEventBindings();
		Component.BindAction(Action, ETriggerEvent::Triggered, Delegate);
		bool bRemovedFirst = Component.RemoveActionEventBinding(0);
		bool bRemovedEmpty = Component.RemoveActionEventBinding(0);
		bool bRemovedNegative = Component.RemoveActionEventBinding(-1);
		return bRemovedFirst && !bRemovedEmpty && !bRemovedNegative;
	}

	bool Observe_RemoveDebugKeyBinding_Nominal(UEnhancedInputComponent Component)
	{
		if (Component is null)
		{
			throw("TS_UEnhancedInputComponent_MutationAndLifecycle_01 setup: required Component is null");
		}
		UTSEnhancedInputMutationHost Host;
		FInputDebugKeyHandlerDynamicSignature Delegate;
		Delegate.BindUFunction(Host, n"OnDebug");
		Component.ClearDebugKeyBindings();
		Component.BindDebugKey(FInputChord(EKeys::F), EInputEvent::IE_Pressed, Delegate, true);
		bool bRemovedFirst = Component.RemoveDebugKeyBinding(0);
		bool bRemovedEmpty = Component.RemoveDebugKeyBinding(0);
		return bRemovedFirst && !bRemovedEmpty;
	}

	bool Observe_RemoveActionValueBinding_Nominal(UEnhancedInputComponent Component)
	{
		if (Component is null)
		{
			throw("TS_UEnhancedInputComponent_MutationAndLifecycle_01 setup: required Component is null");
		}
		UTSEnhancedInputMutationHost Host;
		UInputAction Action = Cast<UInputAction>(NewObject(Host, UInputAction::StaticClass(), n"TestSource.EnhancedInput.RemoveValueAction", true));
		if (Action is null)
		{
			throw("TS_UEnhancedInputComponent_MutationAndLifecycle_01 setup: required Action is null");
		}
		Component.ClearActionValueBindings();
		Component.BindActionValue(Action);
		bool bRemovedFirst = Component.RemoveActionValueBinding(0);
		bool bRemovedEmpty = Component.RemoveActionValueBinding(0);
		return bRemovedFirst && !bRemovedEmpty;
	}

	bool Observe_RemoveBindingByHandle_Nominal(UEnhancedInputComponent Component)
	{
		if (Component is null)
		{
			throw("TS_UEnhancedInputComponent_MutationAndLifecycle_01 setup: required Component is null");
		}
		UTSEnhancedInputMutationHost Host;
		UInputAction Action = Cast<UInputAction>(NewObject(Host, UInputAction::StaticClass(), n"TestSource.EnhancedInput.RemoveHandleAction", true));
		if (Action is null)
		{
			throw("TS_UEnhancedInputComponent_MutationAndLifecycle_01 setup: required Action is null");
		}
		FEnhancedInputActionHandlerDynamicSignature Delegate;
		Delegate.BindUFunction(Host, n"OnAction");
		Component.ClearActionEventBindings();
		FEnhancedInputActionEventBinding& EventBinding = Component.BindAction(Action, ETriggerEvent::Started, Delegate);
		uint32 Handle = EventBinding.GetHandle();
		bool bRemovedHandle = Component.RemoveBindingByHandle(Handle);
		bool bRemovedAgain = Component.RemoveBindingByHandle(Handle);
		bool bRemovedZero = Component.RemoveBindingByHandle(0);
		return Handle != 0 && bRemovedHandle && !bRemovedAgain && !bRemovedZero;
	}

	void ExerciseExpectedFailure()
	{
		UTSEnhancedInputMutationHost Host;
		UEnhancedInputComponent Component = Cast<UEnhancedInputComponent>(NewObject(Host, UEnhancedInputComponent::StaticClass(), n"TestSource.EnhancedInput.ExpectedFailure", true));
		FEnhancedInputActionHandlerDynamicSignature Delegate;
		Delegate.BindUFunction(Host, n"OnAction");
		UInputAction NullAction = nullptr;
		FEnhancedInputActionEventBinding& EventBinding = Component.BindAction(NullAction, ETriggerEvent::Triggered, Delegate);
		uint32 Handle = EventBinding.GetHandle();
	}
}
/** @end */

/**
 * @begin u-enum-index-and-iteration-01-expected-failure
 * @summary Observe UEnum name/index lookup in both directions, including display text and ErrorIfNotFound diagnostics. (expected failure path).
 */
// int32 UEnum.GetIndexByName(FName InName, EGetByNameFlags Flags = EGetByNameFlags::None) const;
// FString UEnum.GetNameStringByIndex(int32 InIndex) const;
// int32 UEnum.GetIndexByNameString(const FString& SearchString, EGetByNameFlags Flags = EGetByNameFlags::None) const;
// FText UEnum.GetDisplayNameTextByIndex(int32 InIndex) const;
// Inputs: UEnum for EAttachmentRule via FindObject("/Script/Engine.EAttachmentRule"),
// index 0 and last NumEnums()-1, KeepWorld name/string, missing
// "DefinitelyMissing", Flags None/CaseSensitive/CheckAuthoredName, and
// ErrorIfNotFound as the diagnostic flag.
// Expected observations: Index 0 returns a non-none name. GetIndexByName of
// that name round-trips to the same index. Invalid index/name returns none
// or INDEX_NONE under Flags None. Display text at 0 is non-empty.
// Boundary/ownership: Lookups copy FName/FString/FText. ErrorIfNotFound on a
// missing name is the diagnostic path. Missing UEnum is setup failure.

namespace TS_UEnum_IndexAndIteration_01
{
	bool Observe_GetNameByIndex_Nominal()
	{
		UEnum EnumObject = Cast<UEnum>(FindObject("/Script/Engine.EAttachmentRule"));
		if (EnumObject is null)
		{
			throw("TS_UEnum_IndexAndIteration_01 setup: required EAttachmentRule UEnum is null");
		}
		int32 Num = EnumObject.NumEnums();
		FName First = EnumObject.GetNameByIndex(0);
		FName Last = EnumObject.GetNameByIndex(Num - 1);
		FName Invalid = EnumObject.GetNameByIndex(-1);
		FName PastEnd = EnumObject.GetNameByIndex(Num + 4);
		return !First.IsNone() && !Last.IsNone() && Invalid.IsNone() && PastEnd.IsNone();
	}

	bool Observe_GetIndexByName_Nominal()
	{
		UEnum EnumObject = Cast<UEnum>(FindObject("/Script/Engine.EAttachmentRule"));
		if (EnumObject is null)
		{
			throw("TS_UEnum_IndexAndIteration_01 setup: required EAttachmentRule UEnum is null");
		}
		FName FirstName = EnumObject.GetNameByIndex(0);
		int32 FirstIndex = EnumObject.GetIndexByName(FirstName);
		int32 FirstDefaultFlags = EnumObject.GetIndexByName(FirstName, EGetByNameFlags::None);
		int32 MissingIndex = EnumObject.GetIndexByName(n"DefinitelyMissing");
		int32 CaseIndex = EnumObject.GetIndexByName(FirstName, EGetByNameFlags::CaseSensitive);
		int32 AuthoredIndex = EnumObject.GetIndexByName(FirstName, EGetByNameFlags::CheckAuthoredName);
		return FirstIndex == 0 &&
			FirstDefaultFlags == 0 &&
			MissingIndex < 0 &&
			CaseIndex == 0 &&
			AuthoredIndex == 0;
	}

	bool Observe_GetNameStringByIndex_Nominal()
	{
		UEnum EnumObject = Cast<UEnum>(FindObject("/Script/Engine.EAttachmentRule"));
		if (EnumObject is null)
		{
			throw("TS_UEnum_IndexAndIteration_01 setup: required EAttachmentRule UEnum is null");
		}
		FString First = EnumObject.GetNameStringByIndex(0);
		FString Invalid = EnumObject.GetNameStringByIndex(-1);
		FString Last = EnumObject.GetNameStringByIndex(EnumObject.NumEnums() - 1);
		return First.Len() > 0 && Invalid.IsEmpty() && Last.Len() > 0;
	}

	bool Observe_GetIndexByNameString_Nominal()
	{
		UEnum EnumObject = Cast<UEnum>(FindObject("/Script/Engine.EAttachmentRule"));
		if (EnumObject is null)
		{
			throw("TS_UEnum_IndexAndIteration_01 setup: required EAttachmentRule UEnum is null");
		}
		FString FirstString = EnumObject.GetNameStringByIndex(0);
		int32 FirstIndex = EnumObject.GetIndexByNameString(FirstString);
		int32 FirstNone = EnumObject.GetIndexByNameString(FirstString, EGetByNameFlags::None);
		int32 MissingIndex = EnumObject.GetIndexByNameString("DefinitelyMissing");
		int32 CaseIndex = EnumObject.GetIndexByNameString(FirstString, EGetByNameFlags::CaseSensitive);
		int32 AuthoredIndex = EnumObject.GetIndexByNameString(FirstString, EGetByNameFlags::CheckAuthoredName);
		return FirstIndex == 0 &&
			FirstNone == 0 &&
			MissingIndex < 0 &&
			CaseIndex == 0 &&
			AuthoredIndex == 0;
	}

	bool Observe_GetDisplayNameTextByIndex_Nominal()
	{
		UEnum EnumObject = Cast<UEnum>(FindObject("/Script/Engine.EAttachmentRule"));
		if (EnumObject is null)
		{
			throw("TS_UEnum_IndexAndIteration_01 setup: required EAttachmentRule UEnum is null");
		}
		FText First = EnumObject.GetDisplayNameTextByIndex(0);
		FText Last = EnumObject.GetDisplayNameTextByIndex(EnumObject.NumEnums() - 1);
		FString FirstString = First.ToString();
		FString LastString = Last.ToString();
		return FirstString.Len() > 0 && LastString.Len() > 0;
	}

	void ExerciseExpectedFailure()
	{
		UEnum EnumObject = Cast<UEnum>(FindObject("/Script/Engine.EAttachmentRule"));
		int32 Missing = EnumObject.GetIndexByName(n"DefinitelyMissing", EGetByNameFlags::ErrorIfNotFound);
		int32 MissingString = EnumObject.GetIndexByNameString("DefinitelyMissing", EGetByNameFlags::ErrorIfNotFound);
	}
}
/** @end */

/**
 * @begin u-enum-namespace-and-global-functions-01-expected-failure
 * @summary Observe EGetByNameFlags enumerators that control reflected enum name lookup. (expected failure path).
 */
// EGetByNameFlags::CaseSensitive; EGetByNameFlags::CheckAuthoredName;
// Inputs: Each enumerator as an explicit flag passed to GetIndexByName on
// EAttachmentRule, the default-argument omission of Flags, a matching first
// enumerator name, and "DefinitelyMissing" with ErrorIfNotFound.
// Expected observations: None, CaseSensitive, and CheckAuthoredName find the
// first enumerator index. Default omission matches None. ErrorIfNotFound on a
// missing name is the diagnostic path.
// Boundary/ownership: Flags only select lookup policy. They do not own the
// UEnum or the search name. Missing UEnum is setup failure.

namespace TS_UEnum_NamespaceAndGlobalFunctions_01
{
	// EGetByNameFlags::None matches default GetIndexByName omission at index 0.
	bool Observe_Surface003_Nominal()
	{
		EGetByNameFlags None = EGetByNameFlags::None;
		UEnum EnumObject = Cast<UEnum>(FindObject("/Script/Engine.EAttachmentRule"));
		if (EnumObject is null)
		{
			throw("TS_UEnum_NamespaceAndGlobalFunctions_01 setup: required EAttachmentRule UEnum is null");
		}
		FName FirstName = EnumObject.GetNameByIndex(0);
		int32 DefaultIndex = EnumObject.GetIndexByName(FirstName);
		int32 NoneIndex = EnumObject.GetIndexByName(FirstName, None);
		return None == EGetByNameFlags::None && DefaultIndex == 0 && NoneIndex == 0;
	}

	// EGetByNameFlags::ErrorIfNotFound still finds a present enumerator at index 0.
	bool Observe_Surface004_Nominal()
	{
		EGetByNameFlags ErrorIfNotFound = EGetByNameFlags::ErrorIfNotFound;
		UEnum EnumObject = Cast<UEnum>(FindObject("/Script/Engine.EAttachmentRule"));
		if (EnumObject is null)
		{
			throw("TS_UEnum_NamespaceAndGlobalFunctions_01 setup: required EAttachmentRule UEnum is null");
		}
		FName FirstName = EnumObject.GetNameByIndex(0);
		int32 FoundIndex = EnumObject.GetIndexByName(FirstName, ErrorIfNotFound);
		return ErrorIfNotFound == EGetByNameFlags::ErrorIfNotFound && FoundIndex == 0;
	}

	// EGetByNameFlags::CaseSensitive finds the first enumerator at index 0.
	bool Observe_Surface005_Nominal()
	{
		EGetByNameFlags CaseSensitive = EGetByNameFlags::CaseSensitive;
		UEnum EnumObject = Cast<UEnum>(FindObject("/Script/Engine.EAttachmentRule"));
		if (EnumObject is null)
		{
			throw("TS_UEnum_NamespaceAndGlobalFunctions_01 setup: required EAttachmentRule UEnum is null");
		}
		FName FirstName = EnumObject.GetNameByIndex(0);
		int32 FoundIndex = EnumObject.GetIndexByName(FirstName, CaseSensitive);
		return CaseSensitive == EGetByNameFlags::CaseSensitive && FoundIndex == 0;
	}

	// EGetByNameFlags::CheckAuthoredName finds index 0 by name and by name string.
	bool Observe_Surface006_Nominal()
	{
		EGetByNameFlags CheckAuthoredName = EGetByNameFlags::CheckAuthoredName;
		UEnum EnumObject = Cast<UEnum>(FindObject("/Script/Engine.EAttachmentRule"));
		if (EnumObject is null)
		{
			throw("TS_UEnum_NamespaceAndGlobalFunctions_01 setup: required EAttachmentRule UEnum is null");
		}
		FName FirstName = EnumObject.GetNameByIndex(0);
		int32 FoundIndex = EnumObject.GetIndexByName(FirstName, CheckAuthoredName);
		FString FirstString = EnumObject.GetNameStringByIndex(0);
		int32 AuthoredStringIndex = EnumObject.GetIndexByNameString(FirstString, CheckAuthoredName);
		return CheckAuthoredName == EGetByNameFlags::CheckAuthoredName &&
			FoundIndex == 0 &&
			AuthoredStringIndex == 0;
	}

	void ExerciseExpectedFailure()
	{
		UEnum EnumObject = Cast<UEnum>(FindObject("/Script/Engine.EAttachmentRule"));
		int32 Missing = EnumObject.GetIndexByName(n"DefinitelyMissing", EGetByNameFlags::ErrorIfNotFound);
	}
}
/** @end */

/**
 * @begin u-game-instance-index-and-iteration-01-expected-failure
 * @summary Observe UGameInstance.GetLocalPlayerByIndex for empty, first, last, and invalid-index access. (expected failure path).
 */
// Runner owns the GameInstance fixture. Null GameInstance is setup failure.
// AS-facing API: ULocalPlayer UGameInstance.GetLocalPlayerByIndex(const int32 Index) const;
// Inputs: Runner-owned game instance, requested Index, and Expected local
// player. Index -1 is the invalid-index diagnostic.
// Expected observations: GetLocalPlayerByIndex(Index) equals Expected.
// Identity of index 0 matches GetFirstGamePlayer when that player exists.
// Boundary/ownership: The returned ULocalPlayer is not owned by the caller.
// Invalid Index is the expected-failure path. SetupOwner=Runner.

namespace TS_UGameInstance_IndexAndIteration_01
{
	bool Observe_GetLocalPlayerByIndex_Nominal(UGameInstance GameInstance, int32 Index, ULocalPlayer Expected)
	{
		if (GameInstance is null)
		{
			throw("TS_UGameInstance_IndexAndIteration_01 setup: required GameInstance is null");
		}
		ULocalPlayer AtIndex = GameInstance.GetLocalPlayerByIndex(Index);
		ULocalPlayer FirstGame = GameInstance.GetFirstGamePlayer();
		if (Index == 0)
		{
			return AtIndex == Expected && AtIndex == FirstGame;
		}
		return AtIndex == Expected;
	}

	void ExerciseExpectedFailure()
	{
		UWorld World = GetCurrentWorld();
		UGameInstance GameInstance = World.GetGameInstance();
		ULocalPlayer Invalid = GameInstance.GetLocalPlayerByIndex(-1);
	}
}
/** @end */

/**
 * @begin u-game-instance-mutation-and-lifecycle-01-expected-failure
 * @summary Observe local-player create/add/remove lifecycle, including OutError writeback on both CreateLocalPlayer overloads. (expected failure path).
 */
// Runner owns the GameInstance fixture. Null GameInstance is setup failure.
// AS-facing API: ULocalPlayer UGameInstance.CreateInitialPlayer(FString& OutError);
// ULocalPlayer UGameInstance.CreateLocalPlayer(int32 ControllerId, FString& OutError, bool bSpawnPlayerController);
// ULocalPlayer UGameInstance.CreateLocalPlayer(FPlatformUserId UserId, FString& OutError, bool bSpawnPlayerController);
// int32 UGameInstance.AddLocalPlayer(ULocalPlayer NewPlayer, FPlatformUserId UserId);
// bool UGameInstance.RemoveLocalPlayer(ULocalPlayer ExistingPlayer);
// Inputs: Runner-owned game instance, empty OutError, controller id 7,
// default FPlatformUserId, bSpawnPlayerController false, and a null
// instance as the diagnostic path.
// Expected observations: Successful create matches bExpectPlayer and grows
// GetNumLocalPlayers when a player is returned. RemoveLocalPlayer is true
// after a successful add of that created player, false for a null player.
// Created players are removed before return when this file added them.
// Boundary/ownership: Created players are owned by the game instance.
// RemoveLocalPlayer does not delete the UObject immediately. SetupOwner=Runner.

namespace TS_UGameInstance_MutationAndLifecycle_01
{
	bool Observe_CreateInitialPlayer_Nominal(UGameInstance GameInstance, bool bExpectPlayer)
	{
		if (GameInstance is null)
		{
			throw("TS_UGameInstance_MutationAndLifecycle_01 setup: required GameInstance is null");
		}
		int32 Before = GameInstance.GetNumLocalPlayers();
		FString OutError;
		ULocalPlayer Initial = GameInstance.CreateInitialPlayer(OutError);
		int32 After = GameInstance.GetNumLocalPlayers();
		bool bCreated = Initial != nullptr;
		if (After > Before && Initial != nullptr)
		{
			GameInstance.RemoveLocalPlayer(Initial);
		}
		return bCreated == bExpectPlayer;
	}

	bool Observe_CreateLocalPlayer_Nominal(UGameInstance GameInstance, bool bExpectPlayer)
	{
		if (GameInstance is null)
		{
			throw("TS_UGameInstance_MutationAndLifecycle_01 setup: required GameInstance is null");
		}
		FString ControllerError;
		ULocalPlayer FromController = GameInstance.CreateLocalPlayer(7, ControllerError, false);
		bool bCreated = FromController != nullptr;
		if (FromController != nullptr)
		{
			GameInstance.RemoveLocalPlayer(FromController);
		}

		FString SpawnError;
		ULocalPlayer SpawnedController = GameInstance.CreateLocalPlayer(8, SpawnError, true);
		if (SpawnedController != nullptr)
		{
			GameInstance.RemoveLocalPlayer(SpawnedController);
		}

		FPlatformUserId UserId;
		FString UserError;
		ULocalPlayer FromUser = GameInstance.CreateLocalPlayer(UserId, UserError, false);
		if (FromUser != nullptr)
		{
			GameInstance.RemoveLocalPlayer(FromUser);
		}
		ULocalPlayer FromUserSpawned = GameInstance.CreateLocalPlayer(UserId, UserError, true);
		if (FromUserSpawned != nullptr)
		{
			GameInstance.RemoveLocalPlayer(FromUserSpawned);
		}

		return bCreated == bExpectPlayer;
	}

	bool Observe_AddLocalPlayer_Nominal(UGameInstance GameInstance)
	{
		if (GameInstance is null)
		{
			throw("TS_UGameInstance_MutationAndLifecycle_01 setup: required GameInstance is null");
		}
		FString OutError;
		int32 Before = GameInstance.GetNumLocalPlayers();
		ULocalPlayer Created = GameInstance.CreateLocalPlayer(9, OutError, false);
		FPlatformUserId UserId;
		int32 AddedIndex = GameInstance.AddLocalPlayer(Created, UserId);
		int32 NullIndex = GameInstance.AddLocalPlayer(nullptr, UserId);
		if (Created != nullptr)
		{
			GameInstance.RemoveLocalPlayer(Created);
		}
		if (Created is null)
		{
			return NullIndex < 0;
		}
		return AddedIndex >= 0 && NullIndex < 0 && GameInstance.GetNumLocalPlayers() == Before;
	}

	bool Observe_RemoveLocalPlayer_Nominal(UGameInstance GameInstance)
	{
		if (GameInstance is null)
		{
			throw("TS_UGameInstance_MutationAndLifecycle_01 setup: required GameInstance is null");
		}
		FString OutError;
		ULocalPlayer Created = GameInstance.CreateLocalPlayer(10, OutError, false);
		bool bRemovedCreated = false;
		if (Created != nullptr)
		{
			bRemovedCreated = GameInstance.RemoveLocalPlayer(Created);
		}
		bool bRemovedNull = GameInstance.RemoveLocalPlayer(nullptr);
		if (Created is null)
		{
			return !bRemovedNull;
		}
		return bRemovedCreated && !bRemovedNull;
	}

	void ExerciseExpectedFailure()
	{
		UGameInstance NullInstance;
		FString OutError;
		ULocalPlayer Created = NullInstance.CreateInitialPlayer(OutError);
	}
}
/** @end */

/**
 * @begin u-game-instance-queries-01-expected-failure
 * @summary Observe local-player count and lookup queries on a runner-owned game instance, including missing keys. (expected failure path).
 */
// APlayerController UGameInstance.GetFirstLocalPlayerController(const UWorld World = nullptr) const;
// ULocalPlayer UGameInstance.FindLocalPlayerFromControllerId(const int32 ControllerId) const;
// ULocalPlayer UGameInstance.FindLocalPlayerFromUniqueNetId(const FUniqueNetIdRepl& UniqueNetId) const;
// ULocalPlayer UGameInstance.GetFirstGamePlayer() const;
// Inputs: Runner-owned GameInstance and World, expected count/controller/
// player handles, controller id 0, empty FUniqueNetIdRepl, and a missing
// controller id.
// Expected observations: GetNumLocalPlayers equals ExpectedCount.
// GetFirstLocalPlayerController with omitted world and with the current world
// both equal ExpectedController. Empty unique-net-id lookup is null.
// GetFirstGamePlayer equals index 0.
// Boundary/ownership: Lookups do not add players. Default World argument uses
// the game instance's own world resolution. Invalid lookup on a null instance
// is the expected-failure path. SetupOwner=Runner.

namespace TS_UGameInstance_Queries_01
{
	bool Observe_GetNumLocalPlayers_Nominal(UGameInstance GameInstance, int32 ExpectedCount)
	{
		if (GameInstance is null)
		{
			throw("TS_UGameInstance_Queries_01 setup: required GameInstance is null");
		}
		return GameInstance.GetNumLocalPlayers() == ExpectedCount;
	}

	bool Observe_GetFirstLocalPlayerController_Nominal(UGameInstance GameInstance, UWorld World, APlayerController Expected)
	{
		if (GameInstance is null)
		{
			throw("TS_UGameInstance_Queries_01 setup: required GameInstance is null");
		}
		APlayerController DefaultWorld = GameInstance.GetFirstLocalPlayerController();
		APlayerController ExplicitWorld = GameInstance.GetFirstLocalPlayerController(World);
		return DefaultWorld == Expected && ExplicitWorld == Expected;
	}

	bool Observe_FindLocalPlayerFromControllerId_Nominal(UGameInstance GameInstance, int32 ControllerId, ULocalPlayer Expected)
	{
		if (GameInstance is null)
		{
			throw("TS_UGameInstance_Queries_01 setup: required GameInstance is null");
		}
		ULocalPlayer Found = GameInstance.FindLocalPlayerFromControllerId(ControllerId);
		ULocalPlayer Missing = GameInstance.FindLocalPlayerFromControllerId(99);
		return Found == Expected && Missing is null;
	}

	bool Observe_FindLocalPlayerFromUniqueNetId_Nominal(UGameInstance GameInstance)
	{
		if (GameInstance is null)
		{
			throw("TS_UGameInstance_Queries_01 setup: required GameInstance is null");
		}
		FUniqueNetIdRepl UniqueNetId;
		ULocalPlayer EmptyId = GameInstance.FindLocalPlayerFromUniqueNetId(UniqueNetId);
		return EmptyId is null;
	}

	bool Observe_GetFirstGamePlayer_Nominal(UGameInstance GameInstance, ULocalPlayer Expected)
	{
		if (GameInstance is null)
		{
			throw("TS_UGameInstance_Queries_01 setup: required GameInstance is null");
		}
		ULocalPlayer First = GameInstance.GetFirstGamePlayer();
		ULocalPlayer IndexZero = GameInstance.GetLocalPlayerByIndex(0);
		return First == Expected && First == IndexZero;
	}

	void ExerciseExpectedFailure()
	{
		UGameInstance NullInstance;
		APlayerController Missing = NullInstance.GetFirstLocalPlayerController();
	}
}
/** @end */

/**
 * @begin u-input-mapping-context-queries-01-expected-failure
 * @summary Observe input-action metadata, mapping field queries, mapping-count lookups, and GetMapping aliasing. (expected failure path).
 */
// EInputActionAccumulationBehavior UInputAction.GetAccumulationBehavior() const;
// const UInputAction Mapping.GetAction() const; FKey Mapping.GetKey() const;
// int32 Mapping.GetModifierCount() const; int32 Mapping.GetTriggerCount() const;
// bool UInputMappingContext.HasMappingForInputAction(const UInputAction Action) const;
// int32 UInputMappingContext.GetMappingCount() const;
// FEnhancedActionKeyMapping& UInputMappingContext.GetMapping(int32 Index);
// Inputs: Default UInputAction metadata, Axis2D + Cumulative after setters, a
// mapped EKeys::W entry, empty context count 0, Index 0 as first valid, a second
// mapping as last valid, a null action lookup, and GetMapping alias mutation.
// Expected observations: Default value type is Boolean. After SetValueType it is
// Axis2D. Empty mapping count is 0. HasMappingForInputAction is true only for
// the mapped action. GetMapping(0) aliases the context so SetKey is visible on
// a later GetMapping(0).
// Boundary/ownership: GetMapping returns a reference into the context. Invalid
// indices follow the native TArray bounds policy. Null NewObject results are
// setup failure.

namespace TS_UInputMappingContext_Queries_01
{
	bool Observe_GetValueType_Nominal()
	{
		UInputAction Action = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), n"TestSource.Mapping.ValueType", true));
		if (Action is null)
		{
			throw("TS_UInputMappingContext_Queries_01 setup: required Action is null");
		}
		EInputActionValueType DefaultType = Action.GetValueType();
		Action.SetValueType(EInputActionValueType::Axis2D);
		EInputActionValueType AxisType = Action.GetValueType();
		Action.SetValueType(EInputActionValueType::Boolean);
		EInputActionValueType BooleanType = Action.GetValueType();
		return DefaultType == EInputActionValueType::Boolean &&
			AxisType == EInputActionValueType::Axis2D &&
			BooleanType == EInputActionValueType::Boolean;
	}

	bool Observe_GetAccumulationBehavior_Nominal()
	{
		UInputAction Action = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), n"TestSource.Mapping.Accumulation", true));
		if (Action is null)
		{
			throw("TS_UInputMappingContext_Queries_01 setup: required Action is null");
		}
		EInputActionAccumulationBehavior DefaultBehavior = Action.GetAccumulationBehavior();
		Action.SetAccumulationBehavior(EInputActionAccumulationBehavior::Cumulative);
		EInputActionAccumulationBehavior Cumulative = Action.GetAccumulationBehavior();
		Action.SetAccumulationBehavior(EInputActionAccumulationBehavior::TakeHighestAbsoluteValue);
		EInputActionAccumulationBehavior Highest = Action.GetAccumulationBehavior();
		return DefaultBehavior == EInputActionAccumulationBehavior::TakeHighestAbsoluteValue &&
			Cumulative == EInputActionAccumulationBehavior::Cumulative &&
			Highest == EInputActionAccumulationBehavior::TakeHighestAbsoluteValue;
	}

	bool Observe_GetAction_Nominal()
	{
		UInputAction Action = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), n"TestSource.Mapping.GetAction", true));
		if (Action is null)
		{
			throw("TS_UInputMappingContext_Queries_01 setup: required Action is null");
		}
		FEnhancedActionKeyMapping Mapping(Action, EKeys::W);
		FEnhancedActionKeyMapping Empty;
		return Mapping.GetAction() == Action && Empty.GetAction() is null;
	}

	bool Observe_GetKey_Nominal()
	{
		UInputAction Action = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), n"TestSource.Mapping.GetKey", true));
		if (Action is null)
		{
			throw("TS_UInputMappingContext_Queries_01 setup: required Action is null");
		}
		FEnhancedActionKeyMapping Mapping(Action, EKeys::W);
		FEnhancedActionKeyMapping Empty;
		return Mapping.GetKey() == EKeys::W && !Empty.GetKey().IsValid();
	}

	bool Observe_GetModifierCount_Nominal()
	{
		UInputAction Action = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), n"TestSource.Mapping.ModifierCount", true));
		UInputMappingContext Context = Cast<UInputMappingContext>(NewObject(GetTransientPackage(), UInputMappingContext::StaticClass(), n"TestSource.Mapping.ModifierCountContext", true));
		if (Action is null)
		{
			throw("TS_UInputMappingContext_Queries_01 setup: required Action is null");
		}
		if (Context is null)
		{
			throw("TS_UInputMappingContext_Queries_01 setup: required Context is null");
		}
		FEnhancedActionKeyMapping& Mapping = Context.MapKey(Action, EKeys::SpaceBar);
		int32 EmptyCount = Mapping.GetModifierCount();
		UInputModifierNegate Negate = Cast<UInputModifierNegate>(NewObject(Context, UInputModifierNegate::StaticClass(), n"TestSource.Mapping.Negate", true));
		if (Negate is null)
		{
			throw("TS_UInputMappingContext_Queries_01 setup: required Modifier is null");
		}
		Mapping.AddModifier(Negate);
		int32 PopulatedCount = Mapping.GetModifierCount();
		return EmptyCount == 0 && PopulatedCount == 1;
	}

	bool Observe_GetTriggerCount_Nominal()
	{
		UInputAction Action = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), n"TestSource.Mapping.TriggerCount", true));
		UInputMappingContext Context = Cast<UInputMappingContext>(NewObject(GetTransientPackage(), UInputMappingContext::StaticClass(), n"TestSource.Mapping.TriggerCountContext", true));
		if (Action is null)
		{
			throw("TS_UInputMappingContext_Queries_01 setup: required Action is null");
		}
		if (Context is null)
		{
			throw("TS_UInputMappingContext_Queries_01 setup: required Context is null");
		}
		FEnhancedActionKeyMapping& Mapping = Context.MapKey(Action, EKeys::SpaceBar);
		int32 EmptyCount = Mapping.GetTriggerCount();
		UInputTriggerDown Down = Cast<UInputTriggerDown>(NewObject(Context, UInputTriggerDown::StaticClass(), n"TestSource.Mapping.Down", true));
		if (Down is null)
		{
			throw("TS_UInputMappingContext_Queries_01 setup: required Trigger is null");
		}
		Mapping.AddTrigger(Down);
		int32 PopulatedCount = Mapping.GetTriggerCount();
		return EmptyCount == 0 && PopulatedCount == 1;
	}

	bool Observe_HasMappingForInputAction_Nominal()
	{
		UInputAction Action = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), n"TestSource.Mapping.HasMapping", true));
		UInputAction Other = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), n"TestSource.Mapping.HasMappingOther", true));
		UInputMappingContext Context = Cast<UInputMappingContext>(NewObject(GetTransientPackage(), UInputMappingContext::StaticClass(), n"TestSource.Mapping.HasMappingContext", true));
		if (Action is null || Other is null)
		{
			throw("TS_UInputMappingContext_Queries_01 setup: required Action is null");
		}
		if (Context is null)
		{
			throw("TS_UInputMappingContext_Queries_01 setup: required Context is null");
		}
		UInputAction NullAction = nullptr;
		bool bEmpty = Context.HasMappingForInputAction(Action);
		bool bNull = Context.HasMappingForInputAction(NullAction);
		Context.MapKey(Action, EKeys::W);
		bool bMapped = Context.HasMappingForInputAction(Action);
		bool bOther = Context.HasMappingForInputAction(Other);
		return !bEmpty && !bNull && bMapped && !bOther;
	}

	bool Observe_GetMappingCount_Nominal()
	{
		UInputAction Action = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), n"TestSource.Mapping.Count", true));
		UInputMappingContext Context = Cast<UInputMappingContext>(NewObject(GetTransientPackage(), UInputMappingContext::StaticClass(), n"TestSource.Mapping.CountContext", true));
		if (Action is null)
		{
			throw("TS_UInputMappingContext_Queries_01 setup: required Action is null");
		}
		if (Context is null)
		{
			throw("TS_UInputMappingContext_Queries_01 setup: required Context is null");
		}
		int32 EmptyCount = Context.GetMappingCount();
		Context.MapKey(Action, EKeys::W);
		int32 FirstCount = Context.GetMappingCount();
		Context.MapKey(Action, EKeys::S);
		int32 LastCount = Context.GetMappingCount();
		return EmptyCount == 0 && FirstCount == 1 && LastCount == 2;
	}

	bool Observe_GetMapping_Nominal()
	{
		UInputAction Action = Cast<UInputAction>(NewObject(GetTransientPackage(), UInputAction::StaticClass(), n"TestSource.Mapping.GetMapping", true));
		UInputMappingContext Context = Cast<UInputMappingContext>(NewObject(GetTransientPackage(), UInputMappingContext::StaticClass(), n"TestSource.Mapping.GetMappingContext", true));
		if (Action is null)
		{
			throw("TS_UInputMappingContext_Queries_01 setup: required Action is null");
		}
		if (Context is null)
		{
			throw("TS_UInputMappingContext_Queries_01 setup: required Context is null");
		}
		Context.MapKey(Action, EKeys::W);
		Context.MapKey(Action, EKeys::S);
		FEnhancedActionKeyMapping& First = Context.GetMapping(0);
		FKey FirstKey = First.GetKey();
		First.SetKey(EKeys::A);
		FEnhancedActionKeyMapping& Alias = Context.GetMapping(0);
		FKey AliasKey = Alias.GetKey();
		FEnhancedActionKeyMapping& Last = Context.GetMapping(1);
		FKey LastKey = Last.GetKey();
		return FirstKey == EKeys::W && AliasKey == EKeys::A && LastKey == EKeys::S;
	}

	void ExerciseExpectedFailure()
	{
		UInputMappingContext Context = Cast<UInputMappingContext>(NewObject(GetTransientPackage(), UInputMappingContext::StaticClass(), n"TestSource.Mapping.InvalidIndex", true));
		FEnhancedActionKeyMapping& Invalid = Context.GetMapping(0);
		FKey InvalidKey = Invalid.GetKey();
	}
}
/** @end */

/**
 * @begin u-object-behavior-01-expected-failure
 * @summary Observe UObject editor/config/script-copy behavior, the canonical null handle, NewObject, and internal asset-literal helpers. (expected failure path).
 */
// Runner owns mutation fixtures except NewObject / literal-asset helpers,
// which are the APIs under test.
// AS-facing API: bool UObject.Modify(bool bAlwaysMarkDirty = true);
// bool UObject.MarkPackageDirty() const;
// bool UObject.ImplementsInterface(const UClass InterfaceClass) const;
// void UObject.ReloadConfig();
// void UObject.CopyScriptPropertiesFrom(const UObject OtherObject);
// const UObject null;
// UObject NewObject(UObject Outer, const TSubclassOf<UObject>& Class, FName Name = NAME_None, bool bTransient = false);
// UObject __CreateLiteralAsset(UClass AssetClass, const FString& Name);
// void __PostLiteralAssetSetup(UObject Asset, const FString& Name);
// Inputs: Runner-owned UObject / carrier instances, default Modify omission vs
// false, UTexture2D and the script class, interface class UInterface,
// canonical null, NAME_None vs n"TSObjectNew", bTransient true/false, literal
// name "TSObjectLiteralAsset", and an empty TSubclassOf as the invalid-class
// diagnostic.
// Expected observations: returned bool is the exact comparison.
// Boundary/ownership: NewObject outer-owns the result. Empty Class throws.
// Literal helpers borrow AssetClass and copy Name. SetupOwner=Runner for
// mutation fixtures.

UCLASS()
class UTSObjectBehaviorCarrier : UObject
{
	UPROPERTY()
	int StoredValue = 7;
}

namespace TS_UObject_Behavior_01
{
	// UObject.Modify records a transaction snapshot; runner supplies the expected bools.
	bool Observe_Modify_Nominal(UObject Object, bool bExpectDefault, bool bExpectAlways, bool bExpectNotAlways)
	{
		if (Object is null)
		{
			throw("TS_UObject_Behavior_01 setup: required Object is null");
		}
		return Object.Modify() == bExpectDefault && Object.Modify(true) == bExpectAlways && Object.Modify(false) == bExpectNotAlways;
	}

	// MarkPackageDirty returns whether the package newly became dirty.
	bool Observe_MarkPackageDirty_Nominal(UObject Object, bool bExpectFirst, bool bExpectSecond)
	{
		if (Object is null)
		{
			throw("TS_UObject_Behavior_01 setup: required Object is null");
		}
		bool bFirst = Object.MarkPackageDirty();
		bool bSecond = Object.MarkPackageDirty();
		return bFirst == bExpectFirst && bSecond == bExpectSecond;
	}

	// ImplementsInterface is false for UInterface and UObject on a plain UObject.
	bool Observe_ImplementsInterface_Nominal(UObject Object)
	{
		if (Object is null)
		{
			throw("TS_UObject_Behavior_01 setup: required Object is null");
		}
		return !Object.ImplementsInterface(UInterface::StaticClass()) && !Object.ImplementsInterface(UObject::StaticClass());
	}

	// ReloadConfig returns after reload; class identity is unchanged.
	bool Observe_ReloadConfig_Nominal(UObject Object)
	{
		if (Object is null)
		{
			throw("TS_UObject_Behavior_01 setup: required Object is null");
		}
		UClass Before = Object.GetClass();
		Object.ReloadConfig();
		Object.ReloadConfig();
		return Object.GetClass() == Before && IsValid(Object);
	}

	// CopyScriptPropertiesFrom copies StoredValue from Source onto Target.
	bool Observe_CopyScriptPropertiesFrom_Nominal(UTSObjectBehaviorCarrier Source, UTSObjectBehaviorCarrier Target)
	{
		if (Source is null)
		{
			throw("TS_UObject_Behavior_01 setup: required Source is null");
		}
		if (Target is null)
		{
			throw("TS_UObject_Behavior_01 setup: required Target is null");
		}
		Source.StoredValue = 21;
		Target.StoredValue = 0;
		Target.CopyScriptPropertiesFrom(Source);
		return Target.StoredValue == 21 && Source.StoredValue == 21;
	}

	// Canonical null equals nullptr and fails IsValid.
	bool Observe_Surface047_Nominal()
	{
		UObject CanonicalNull = null;
		UObject ExplicitNull = nullptr;
		return CanonicalNull is null && CanonicalNull == ExplicitNull && !IsValid(null);
	}

	// NewObject returns a live object of the requested class and name.
	bool Observe_NewObject_Nominal()
	{
		UPackage Transient = GetTransientPackage();
		if (Transient is null)
		{
			throw("TS_UObject_Behavior_01 setup: required Transient package is null");
		}
		UObject Named = NewObject(Transient, UTexture2D::StaticClass(), n"TSObjectNew", true);
		UObject DefaultName = NewObject(Transient, UTexture2D::StaticClass());
		UObject NonTransient = NewObject(Transient, UTSObjectBehaviorCarrier::StaticClass(), n"TSObjectNewCarrier", false);
		UObject NullOuter = NewObject(nullptr, UTexture2D::StaticClass(), n"TSObjectNewNullOuter", true);
		return Named != nullptr && Named.GetName() == n"TSObjectNew" && Named.GetClass() == UTexture2D::StaticClass() && DefaultName != nullptr && NonTransient != nullptr && NullOuter != nullptr;
	}

	// __CreateLiteralAsset returns a live asset; repeating the same name reuses it.
	bool Observe___CreateLiteralAsset_Nominal()
	{
		UObject Asset = __CreateLiteralAsset(UTexture2D::StaticClass(), "TSObjectLiteralAsset");
		UObject Repeat = __CreateLiteralAsset(UTexture2D::StaticClass(), "TSObjectLiteralAsset");
		return Asset != nullptr && Repeat == Asset && Asset.GetClass() == UTexture2D::StaticClass();
	}

	// __PostLiteralAssetSetup returns after setup on a live literal asset.
	bool Observe___PostLiteralAssetSetup_Nominal()
	{
		UObject Asset = __CreateLiteralAsset(UTexture2D::StaticClass(), "TSObjectLiteralAssetSetup");
		if (Asset is null)
		{
			throw("TS_UObject_Behavior_01 setup: required literal Asset is null");
		}
		__PostLiteralAssetSetup(Asset, "TSObjectLiteralAssetSetup");
		__PostLiteralAssetSetup(Asset, "TSObjectLiteralAssetSetup");
		return Asset.GetClass() == UTexture2D::StaticClass() && IsValid(Asset);
	}

	void ExerciseExpectedFailure()
	{
		TSubclassOf<UObject> EmptyClass;
		UObject Created = NewObject(GetTransientPackage(), EmptyClass, n"TSObjectInvalidClass", true);
	}
}
/** @end */

/**
 * @begin u-object-queries-02-expected-failure
 * @summary Observe UObject name/path/IsA/IsValid queries and UClass script declaration helpers. (expected failure path).
 */
// Runner owns the Object fixture. Script-class helpers use the in-file carrier.
// AS-facing API: FName UObject.GetName() const;
// FString UObject.GetFullName(const UObject StopOuter = nullptr) const;
// FString UObject.GetPathName(const UObject StopOuter = nullptr) const;
// bool UObject.IsA(const UClass Class) const; bool IsValid(const UObject Object);
// UObject UClass.GetDefaultObject() const;
// FString UClass.GetSourceFilePath() const;
// FString UClass.GetScriptModuleName() const;
// FString UClass.GetScriptTypeDeclaration() const;
// bool UClass.IsFunctionImplementedInScript(FName InFunctionName) const;
// Inputs: Runner-owned UObject, StopOuter, Matching/NonMatching classes, and
// n"ReadStoredValue" vs n"MissingFunction" on the script carrier.
// Expected observations: returned bool is the exact comparison.
// Boundary/ownership: Name/path strings are copies. GetDefaultObject returns
// the CDO without transferring ownership. Calling GetDefaultObject on a null
// UClass is the invalid-class diagnostic path.

UCLASS()
class UTSObjectQueries02Carrier : UObject
{
	UPROPERTY()
	int StoredValue = 7;

	UFUNCTION()
	int ReadStoredValue()
	{
		return StoredValue;
	}
}

namespace TS_UObject_Queries_02
{
	bool Observe_GetName_Nominal(UObject Object, const FName& Expected)
	{
		if (Object is null)
		{
			throw("TS_UObject_Queries_02 setup: required Object is null");
		}
		return Object.GetName() == Expected;
	}

	bool Observe_GetFullName_Nominal(UObject Object, UObject StopOuter, const FString& ExpectedName)
	{
		if (Object is null)
		{
			throw("TS_UObject_Queries_02 setup: required Object is null");
		}
		FString Full = Object.GetFullName();
		FString Stopped = Object.GetFullName(StopOuter);
		FString WithNullStop = Object.GetFullName(nullptr);
		return Full.Contains(ExpectedName) && Stopped.Len() > 0 && WithNullStop.Len() > 0;
	}

	bool Observe_GetPathName_Nominal(UObject Object, UObject StopOuter, const FString& ExpectedName)
	{
		if (Object is null)
		{
			throw("TS_UObject_Queries_02 setup: required Object is null");
		}
		FString Path = Object.GetPathName();
		FString Stopped = Object.GetPathName(StopOuter);
		FString WithNullStop = Object.GetPathName(nullptr);
		return Path.Contains(ExpectedName) && Stopped.Len() > 0 && WithNullStop.Len() > 0;
	}

	bool Observe_IsA_Nominal(UObject Object, UClass Matching, UClass NonMatching)
	{
		if (Object is null)
		{
			throw("TS_UObject_Queries_02 setup: required Object is null");
		}
		if (Matching is null)
		{
			throw("TS_UObject_Queries_02 setup: required Matching class is null");
		}
		if (NonMatching is null)
		{
			throw("TS_UObject_Queries_02 setup: required NonMatching class is null");
		}
		return Object.IsA(Matching) && Object.IsA(UObject::StaticClass()) && !Object.IsA(NonMatching);
	}

	bool Observe_IsValid_Nominal(UObject Object)
	{
		if (Object is null)
		{
			throw("TS_UObject_Queries_02 setup: required Object is null");
		}
		UObject NullObject = nullptr;
		return IsValid(Object) && !IsValid(NullObject) && !IsValid(null);
	}

	bool Observe_GetDefaultObject_Nominal(UClass Class)
	{
		if (Class is null)
		{
			throw("TS_UObject_Queries_02 setup: required Class is null");
		}
		UObject Cdo = Class.GetDefaultObject();
		UClass ScriptClass = UTSObjectQueries02Carrier::StaticClass();
		if (ScriptClass is null)
		{
			throw("TS_UObject_Queries_02 setup: required ScriptClass is null");
		}
		UObject ScriptCdo = ScriptClass.GetDefaultObject();
		return Cdo != nullptr && Cdo.IsA(Class) && ScriptCdo != nullptr;
	}

	bool Observe_GetSourceFilePath_Nominal()
	{
		UClass NativeClass = UTexture2D::StaticClass();
		if (NativeClass is null)
		{
			throw("TS_UObject_Queries_02 setup: required NativeClass is null");
		}
		FString NativePath = NativeClass.GetSourceFilePath();
		UClass ScriptClass = UTSObjectQueries02Carrier::StaticClass();
		if (ScriptClass is null)
		{
			throw("TS_UObject_Queries_02 setup: required ScriptClass is null");
		}
		FString ScriptPath = ScriptClass.GetSourceFilePath();
		return NativePath.Len() == 0 && ScriptPath.Len() > 0;
	}

	bool Observe_GetScriptModuleName_Nominal()
	{
		UClass NativeClass = UTexture2D::StaticClass();
		if (NativeClass is null)
		{
			throw("TS_UObject_Queries_02 setup: required NativeClass is null");
		}
		FString NativeModule = NativeClass.GetScriptModuleName();
		UClass ScriptClass = UTSObjectQueries02Carrier::StaticClass();
		if (ScriptClass is null)
		{
			throw("TS_UObject_Queries_02 setup: required ScriptClass is null");
		}
		FString ScriptModule = ScriptClass.GetScriptModuleName();
		return NativeModule.Len() == 0 && ScriptModule.Len() > 0;
	}

	bool Observe_GetScriptTypeDeclaration_Nominal()
	{
		UClass NativeClass = UTexture2D::StaticClass();
		if (NativeClass is null)
		{
			throw("TS_UObject_Queries_02 setup: required NativeClass is null");
		}
		FString NativeDecl = NativeClass.GetScriptTypeDeclaration();
		UClass ScriptClass = UTSObjectQueries02Carrier::StaticClass();
		if (ScriptClass is null)
		{
			throw("TS_UObject_Queries_02 setup: required ScriptClass is null");
		}
		FString ScriptDecl = ScriptClass.GetScriptTypeDeclaration();
		return NativeDecl.Len() == 0 && ScriptDecl.Len() > 0 && ScriptDecl.Contains("UTSObjectQueries02Carrier");
	}

	bool Observe_IsFunctionImplementedInScript_Nominal()
	{
		UClass NativeClass = UTexture2D::StaticClass();
		if (NativeClass is null)
		{
			throw("TS_UObject_Queries_02 setup: required NativeClass is null");
		}
		bool bNativeImplemented = NativeClass.IsFunctionImplementedInScript(n"ReadStoredValue");
		UClass ScriptClass = UTSObjectQueries02Carrier::StaticClass();
		if (ScriptClass is null)
		{
			throw("TS_UObject_Queries_02 setup: required ScriptClass is null");
		}
		bool bScriptImplemented = ScriptClass.IsFunctionImplementedInScript(n"ReadStoredValue");
		bool bMissingImplemented = ScriptClass.IsFunctionImplementedInScript(n"MissingFunction");
		bool bNoneImplemented = ScriptClass.IsFunctionImplementedInScript(NAME_None);
		return !bNativeImplemented && bScriptImplemented && !bMissingImplemented && !bNoneImplemented;
	}

	void ExerciseExpectedFailure()
	{
		UClass NullClass;
		UObject Cdo = NullClass.GetDefaultObject();
	}
}
/** @end */

/**
 * @begin u-skinned-mesh-component-behavior-01-expected-failure
 * @summary Observe InvalidateCachedBounds forcing bounds recalculation, plus a null-receiver diagnostic. (expected failure path).
 */
// Runner owns the Mesh fixture.
// AS-facing API: void USkinnedMeshComponent.InvalidateCachedBounds();
// Inputs: Runner-owned USkinnedMeshComponent, a repeated invalidate, and a
// null component handle as the diagnostic path.
// Expected observations: After invalidate, GetBoundsExtent axes are >= 0 and
// a second invalidate keeps the same non-negative extent.
// Boundary/ownership: Cached bounds belong to the component. Calling the method
// on a null handle is the expected-failure path. SetupOwner=Runner.

namespace TS_USkinnedMeshComponent_Behavior_01
{
	bool Observe_InvalidateCachedBounds_Nominal(USkinnedMeshComponent Mesh)
	{
		if (Mesh is null)
		{
			throw("TS_USkinnedMeshComponent_Behavior_01 setup: required Mesh is null");
		}
		Mesh.InvalidateCachedBounds();
		FVector ExtentAfter = Mesh.GetBoundsExtent();
		Mesh.InvalidateCachedBounds();
		FVector ExtentRepeated = Mesh.GetBoundsExtent();
		return ExtentAfter.X >= 0.0 && ExtentAfter.Y >= 0.0 && ExtentAfter.Z >= 0.0 && ExtentRepeated.Equals(ExtentAfter);
	}

	void ExerciseExpectedFailure()
	{
		USkinnedMeshComponent NullComponent;
		NullComponent.InvalidateCachedBounds();
	}
}
/** @end */

/**
 * @begin world-collision-behavior-01-expected-failure
 * @summary Observe FTraceHandle constructors and packed fields plus FTraceDatum construction and line/sweep result fields, including empty OutHits. (expected failure path).
 */
// uint64 FTraceHandle._Handle; uint32 FTraceHandle._FrameNumber;
// uint32 FTraceHandle._Index; FTraceDatum Data(); FVector FTraceDatum.Start;
// FVector FTraceDatum.End; FQuat FTraceDatum.Rot; TArray<FHitResult> FTraceDatum.OutHits;
// Inputs: Default handle, packed uint64 0 and 1, default FTraceDatum, Start
// (0,0,100), End (0,0,0), identity rotation, and an empty OutHits diagnostic.
// Expected observations: Default handle is invalid and _Handle is 0. Packed
// construction stores _Handle. Default FTraceDatum has empty OutHits. Assigned
// Start/End/Rot round-trip. Adding a hit grows OutHits.
// Boundary/ownership: _FrameNumber/_Index decode the packed handle. OutHits is
// value storage on the datum. Indexing empty OutHits is the expected-failure
// path.

namespace TS_WorldCollision_Behavior_01
{
	// Default FTraceHandle is invalid and packed _Handle is 0.
	bool Observe_Handle_Nominal()
	{
		FTraceHandle Handle;
		return !Handle.IsValid() && Handle._Handle == 0;
	}

	// Packed FTraceHandle(0) is invalid; FTraceHandle(1) stores _Handle 1.
	bool Observe_Surface010_Nominal()
	{
		uint64 ZeroValue = 0;
		FTraceHandle Zero(ZeroValue);
		uint64 PackedValue = 1;
		FTraceHandle Packed(PackedValue);
		return !Zero.IsValid() && Packed._Handle == PackedValue && Packed.IsValid();
	}

	// Default _Handle is 0; packed construction round-trips _Handle.
	bool Observe_Surface011_Nominal()
	{
		FTraceHandle Handle;
		uint64 PackedValue = 1;
		FTraceHandle Packed(PackedValue);
		return Handle._Handle == 0 && Packed._Handle == PackedValue;
	}

	// Default frame/index are 0; packed value 1 decodes as FrameNumber 1 and Index 0.
	bool Observe_Surface012_Nominal()
	{
		FTraceHandle Handle;
		uint64 PackedValue = 1;
		FTraceHandle Packed(PackedValue);
		return Handle._FrameNumber == 0 && Handle._Index == 0 && Packed._FrameNumber == 1 && Packed._Index == 0;
	}

	// Default FTraceDatum OutHits is empty; copy preserves emptiness.
	bool Observe_Data_Nominal()
	{
		FTraceDatum Data;
		FTraceDatum Copied = Data;
		return Data.OutHits.Num() == 0 && Copied.OutHits.Num() == 0;
	}

	// FTraceDatum.Start defaults to zero and round-trips (0,0,100).
	bool Observe_Surface015_Nominal()
	{
		FTraceDatum Data;
		FVector DefaultStart = Data.Start;
		Data.Start = FVector(0.0, 0.0, 100.0);
		FVector Written = Data.Start;
		return DefaultStart.IsNearlyZero() && Written.Z == 100.0;
	}

	// FTraceDatum.End defaults to zero and round-trips (0,0,0).
	bool Observe_Surface016_Nominal()
	{
		FTraceDatum Data;
		FVector DefaultEnd = Data.End;
		Data.End = FVector(0.0, 0.0, 0.0);
		FVector Written = Data.End;
		return DefaultEnd.IsNearlyZero() && Written.IsNearlyZero();
	}

	// FTraceDatum.Rot defaults to identity and round-trips FQuat::Identity.
	bool Observe_Surface017_Nominal()
	{
		FTraceDatum Data;
		FQuat DefaultRot = Data.Rot;
		Data.Rot = FQuat::Identity;
		FQuat Written = Data.Rot;
		return DefaultRot.IsIdentity() && Written.IsIdentity();
	}

	// Adding a default FHitResult grows OutHits to 1; the hit is non-blocking.
	bool Observe_Surface018_Nominal()
	{
		FTraceDatum Data;
		int32 Before = Data.OutHits.Num();
		FHitResult Hit;
		Data.OutHits.Add(Hit);
		int32 After = Data.OutHits.Num();
		FHitResult First = Data.OutHits[0];
		return Before == 0 && After == 1 && !First.GetbBlockingHit();
	}

	void ExerciseExpectedFailure()
	{
		FTraceDatum Data;
		FHitResult Missing = Data.OutHits[0];
	}
}
/** @end */
