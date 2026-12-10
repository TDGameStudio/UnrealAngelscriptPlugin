/**
 * @summary UObject reachability, weak pointers, and collectability.
 * @topic Unreal, CoreUObject, GameTest
 */

/**
 * @begin g-c-basic-reclaim
 * @summary A basic GC reclaim: a UObject held only by a local variable, whose reference is cleared before collection, must be collected and its weak reference invalidated.
 * @topic BeginPlay
 */
UCLASS()
class ACoverageGCBasicReclaimActor : AActor
{
	UPROPERTY()
	bool WeakRefInvalidatedAfterGC = false;

	// Creates an object, drops the only reference, and collects it.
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

	// Observe that a locally constructed actor has not run the probe.
	UFUNCTION()
	bool GCBasicReclaimFlagDefaultsToFalse()
	{
		return WeakRefInvalidatedAfterGC == false;
	}
}
/** @end */

/**
 * @begin g-c-collection-methods
 * @summary The two GC entry points, CollectGarbageNow and ForceGarbageCollectionNow, both reclaim an object whose only reference was a cleared local. The flags record each outcome separately.
 * @topic BeginPlay
 */
UCLASS()
class ACoverageGCCollectionMethodsActor : AActor
{
	UPROPERTY()
	bool CollectGarbageWorked = false;

	UPROPERTY()
	bool ForceGarbageCollectionWorked = false;

	// Runs both collection entry points over dropped locals.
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

	// Observe that a locally constructed actor has run neither collection.
	UFUNCTION()
	bool GCCollectionMethodsFlagsDefaultToFalse()
	{
		if (CollectGarbageWorked)
		{
			return false;
		}

		return !ForceGarbageCollectionWorked;
	}
}
/** @end */

/**
 * @begin g-c-container-protection
 * @summary UPROPERTY containers keep UObjects alive across collection: one object held in a TArray and one in a TMap both survive a forced GC after their locals are cleared.
 * @topic BeginPlay
 */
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

	// Stores two objects in the containers and forces collection.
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

	// Observe that a locally constructed actor starts with empty containers.
	UFUNCTION()
	bool GCContainerProtectionDefaultEmpty()
	{
		if (ObjectArray.Num() != 0)
		{
			return false;
		}

		if (ObjectMap.Num() != 0)
		{
			return false;
		}

		if (ArrayObjectSurvivedGC)
		{
			return false;
		}

		return !MapObjectSurvivedGC;
	}
}
/** @end */

/**
 * @begin g-c-cross-frame-hold
 * @summary A UPROPERTY hold surviving multi-frame collection: the object is held in BeginPlay and verified alive after three ticks and a forced GC at the third.
 * @topic BeginPlay
 */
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

	// Creates the object and holds it in a UPROPERTY.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		// Create object and hold it
		HeldObject = NewObject(GetTransientPackage(), UTexture2D::StaticClass());
		WeakRef = HeldObject;
	}

	// Counts ticks and verifies the hold on the third frame.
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

	// Observe that a locally constructed actor holds nothing yet.
	UFUNCTION()
	bool GCCrossFrameHoldDefaultEmpty()
	{
		if (HeldObject != nullptr)
		{
			return false;
		}

		if (FrameCount != 0)
		{
			return false;
		}

		return !ObjectValidAfterMultipleFrames;
	}
}
/** @end */

/**
 * @begin g-c-is-valid-check
 * @summary IsValid behaviour across a collection cycle: it reports true for a live object before GC, and reports false once the object has been collected and retrieved through a weak reference.
 * @topic BeginPlay
 */
UCLASS()
class ACoverageGCIsValidCheckActor : AActor
{
	UPROPERTY()
	bool IsValidReturnedTrueBeforeGC = false;

	UPROPERTY()
	bool IsValidDetectedInvalidObject = false;

	// Checks IsValid before and after a forced collection.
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

	// Observe that a locally constructed actor has run neither check.
	UFUNCTION()
	bool GCIsValidCheckFlagsDefaultToFalse()
	{
		if (IsValidReturnedTrueBeforeGC)
		{
			return false;
		}

		return !IsValidDetectedInvalidObject;
	}
}
/** @end */

/**
 * @begin g-c-new-object-outer-and-collection
 * @summary NewObject with a named outer plus the reclaim of the unreferenced result: the object is created with GetTransientPackage as outer, verified, then collected once its only reference is cleared.
 * @topic BeginPlay
 */
UCLASS()
class ACoverageGCNewObjectOuterActor : AActor
{
	UPROPERTY()
	bool NewObjectCreatedWithOuter = false;

	UPROPERTY()
	bool UnreferencedNewObjectCollected = false;

	// Creates the object, verifies its outer, then collects it.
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

	// Observe that a locally constructed actor has run neither step.
	UFUNCTION()
	bool GCNewObjectOuterFlagsDefaultToFalse()
	{
		if (NewObjectCreatedWithOuter)
		{
			return false;
		}

		return !UnreferencedNewObjectCollected;
	}
}
/** @end */

/**
 * @begin g-c-root-reachability
 * @summary GC root reachability: an object added to the root set survives collection, and removing it from the root set allows collection again.
 * @topic BeginPlay
 */
UCLASS()
class ACoverageGCRootReachabilityActor : AActor
{
	UPROPERTY()
	bool RootedObjectSurvivedGC = false;

	UPROPERTY()
	bool RemovedRootAllowedCollection = false;

	// Roots an object, collects, unroots it, and collects again.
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

	// Observe that a locally constructed actor has run neither phase.
	UFUNCTION()
	bool GCRootReachabilityFlagsDefaultToFalse()
	{
		if (RootedObjectSurvivedGC)
		{
			return false;
		}

		return !RemovedRootAllowedCollection;
	}
}
/** @end */

/**
 * @begin g-c-strong-cycle-reclaim
 * @summary A two-node UObject cycle held only by its own UPROPERTY edges is collected once the external locals are cleared, because the GC resolves reference cycles.
 * @topic BeginPlay
 */
// A cycle node whose single edge points back at its partner.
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

	// Builds the cycle, then clears the locals and collects.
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

	// Observe that a locally constructed actor has built no cycle.
	UFUNCTION()
	bool GCStrongCycleFlagsDefaultToFalse()
	{
		if (StrongCycleCreated)
		{
			return false;
		}

		return !StrongCycleCollected;
	}
}
/** @end */

/**
 * @begin g-c-weak-ptr-invalidation
 * @summary Weak pointer invalidation across collection: the weak reference is valid while a strong local exists and becomes invalid once that local is cleared and GC runs.
 * @topic BeginPlay
 */
UCLASS()
class ACoverageGCWeakPtrInvalidationActor : AActor
{
	UPROPERTY()
	bool WeakPtrValidBeforeGC = false;

	UPROPERTY()
	bool WeakPtrInvalidAfterGC = false;

	// Checks the weak reference before and after collection.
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

	// Observe that a locally constructed actor has run neither check.
	UFUNCTION()
	bool GCWeakPtrFlagsDefaultToFalse()
	{
		if (WeakPtrValidBeforeGC)
		{
			return false;
		}

		return !WeakPtrInvalidAfterGC;
	}
}
/** @end */

/**
 * @begin g-c-local-variable-no-protection
 * @summary A local variable in AngelScript does not keep a UObject alive across garbage collection, unlike a C++ stack variable. BeginPlay holds an object only in a local, forces collection, and records whether a weak reference to.
 * @topic BeginPlay
 */
UCLASS()
class ACoverageGCLocalVariableNoProtectionActor : AActor
{
	UPROPERTY()
	bool LocalVariableDidNotProtect = false;

	// Holds an object only in a local, then forces collection.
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

	// Runs the local-scope probe during play.
	UFUNCTION(BlueprintOverride)
	void BeginPlay()
	{
		TestLocalScope();
	}

	// Observe the state of a locally constructed actor before BeginPlay.
	UFUNCTION()
	bool GCLocalFlagDefaultsToFalse()
	{
		return LocalVariableDidNotProtect == false;
	}
}
/** @end */
