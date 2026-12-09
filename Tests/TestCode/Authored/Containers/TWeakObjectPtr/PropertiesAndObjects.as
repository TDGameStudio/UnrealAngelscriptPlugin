/**
 * @summary TWeakObjectPtr UPROPERTY, cycle breaking, and garbage-collection invalidation tests.
 * @topic Containers, TWeakObjectPtr, GameHost, Positive, UObject, Properties
 */

/**
 * @begin WeakProperties
 * @summary TWeakObjectPtr UPROPERTY isolation, target retention, back-reference cycle breaking, and clearing.
 */
UCLASS()
class UTWeakObjectPtrPropertyHolder : UObject
{
	UPROPERTY()
	TWeakObjectPtr<UObject> WeakRef;

	UPROPERTY()
	TWeakObjectPtr<AActor> WeakActor;
}

UCLASS()
class UTWeakObjectPtrPropertyOwner : UObject
{
	UPROPERTY()
	UObject StrongRef;

	UPROPERTY()
	TWeakObjectPtr<UObject> BackRef;
}

bool WeakPropertiesStartNull()
{
	UTWeakObjectPtrPropertyHolder Holder = Cast<UTWeakObjectPtrPropertyHolder>(NewObject(GetTransientPackage(), UTWeakObjectPtrPropertyHolder::StaticClass(), FName("TWeakObjProp_Unset"), true));
	if (Holder == nullptr)
	{
		return false;
	}

	return !Holder.WeakRef.IsValid()
		&& Holder.WeakRef.Get() == nullptr
		&& Holder.WeakRef.IsExplicitlyNull()
		&& !Holder.WeakActor.IsValid()
		&& Holder.WeakActor.IsExplicitlyNull();
}

bool WeakPropertiesArePerInstance()
{
	UTWeakObjectPtrPropertyHolder First = Cast<UTWeakObjectPtrPropertyHolder>(NewObject(GetTransientPackage(), UTWeakObjectPtrPropertyHolder::StaticClass(), FName("TWeakObjProp_First"), true));
	UTWeakObjectPtrPropertyHolder Second = Cast<UTWeakObjectPtrPropertyHolder>(NewObject(GetTransientPackage(), UTWeakObjectPtrPropertyHolder::StaticClass(), FName("TWeakObjProp_Second"), true));
	if (First == nullptr || Second == nullptr || First == Second)
	{
		return false;
	}

	First.WeakRef = NewObject(GetTransientPackage(), UTWeakObjectPtrPropertyHolder::StaticClass(), FName("TWeakObjProp_Shared"), true);
	return First.WeakRef.IsValid() && !Second.WeakRef.IsValid();
}

bool WeakPropertyKeepsTarget()
{
	UTWeakObjectPtrPropertyHolder Holder = Cast<UTWeakObjectPtrPropertyHolder>(NewObject(GetTransientPackage(), UTWeakObjectPtrPropertyHolder::StaticClass(), FName("TWeakObjProp_Set"), true));
	if (Holder == nullptr)
	{
		return false;
	}

	UObject Target = NewObject(GetTransientPackage(), UTWeakObjectPtrPropertyHolder::StaticClass(), FName("TWeakObjProp_Target"), true);
	if (Target == nullptr)
	{
		return false;
	}

	Holder.WeakRef = Target;
	return Holder.WeakRef.IsValid()
		&& Holder.WeakRef.Get() == Target
		&& !Holder.WeakRef.IsExplicitlyNull();
}

bool BackReferenceBreaksCycle()
{
	UTWeakObjectPtrPropertyOwner First = Cast<UTWeakObjectPtrPropertyOwner>(NewObject(GetTransientPackage(), UTWeakObjectPtrPropertyOwner::StaticClass(), FName("TWeakObjProp_OwnerA"), true));
	UTWeakObjectPtrPropertyOwner Second = Cast<UTWeakObjectPtrPropertyOwner>(NewObject(GetTransientPackage(), UTWeakObjectPtrPropertyOwner::StaticClass(), FName("TWeakObjProp_OwnerB"), true));
	if (First == nullptr || Second == nullptr || First == Second)
	{
		return false;
	}

	First.StrongRef = Second;
	Second.BackRef = First;

	return First.StrongRef == Second
		&& Second.BackRef.IsValid()
		&& Second.BackRef.Get() == First;
}

bool ClearingWeakPropertyMakesItExplicitlyNull()
{
	UTWeakObjectPtrPropertyOwner First = Cast<UTWeakObjectPtrPropertyOwner>(NewObject(GetTransientPackage(), UTWeakObjectPtrPropertyOwner::StaticClass(), FName("TWeakObjProp_ClearA"), true));
	UTWeakObjectPtrPropertyOwner Second = Cast<UTWeakObjectPtrPropertyOwner>(NewObject(GetTransientPackage(), UTWeakObjectPtrPropertyOwner::StaticClass(), FName("TWeakObjProp_ClearB"), true));
	if (First == nullptr || Second == nullptr || First == Second)
	{
		return false;
	}

	Second.BackRef = First;
	if (!Second.BackRef.IsValid())
	{
		return false;
	}

	Second.BackRef = nullptr;
	return !Second.BackRef.IsValid()
		&& Second.BackRef.Get() == nullptr
		&& Second.BackRef.IsExplicitlyNull();
}

bool Verify_WeakProperties()
{
	if (!WeakPropertiesStartNull()) return false;
	if (!WeakPropertiesArePerInstance()) return false;
	if (!WeakPropertyKeepsTarget()) return false;
	if (!BackReferenceBreaksCycle()) return false;
	if (!ClearingWeakPropertyMakesItExplicitlyNull()) return false;
	return true;
}
/** @end */

/**
 * @begin LifetimeAndInvalidation
 * @summary TWeakObjectPtr GC invalidation, stale vs explicitly-null states.
 */
UCLASS()
class UTWeakObjectPtrInvalidationObject : UObject
{
}

bool HandClearedIsExplicitlyNull()
{
	UObject Target = NewObject(GetTransientPackage(), UTWeakObjectPtrInvalidationObject::StaticClass(), FName("TWeakObjInvalid_Cleared"), true);
	if (Target == nullptr)
	{
		return false;
	}

	TWeakObjectPtr<UObject> Weak;
	Weak = Target;
	Weak = nullptr;

	return !Weak.IsValid() && Weak.IsExplicitlyNull();
}

bool InvalidatedIsNotExplicitlyNull()
{
	TWeakObjectPtr<UObject> Weak;

	{
		UObject Target = NewObject(GetTransientPackage(), UTWeakObjectPtrInvalidationObject::StaticClass(), FName("TWeakObjInvalid_NotNull"), true);
		if (Target == nullptr)
		{
			return false;
		}

		Weak = Target;
	}

	CoverageGC::CollectGarbageNow();

	return !Weak.IsValid() && !Weak.IsExplicitlyNull();
}

bool InvalidatedIsStaleNotExplicitlyNull()
{
	TWeakObjectPtr<UObject> Weak;

	{
		UObject Target = NewObject(GetTransientPackage(), UTWeakObjectPtrInvalidationObject::StaticClass(), FName("TWeakObjInvalid_Stale"), true);
		if (Target == nullptr)
		{
			return false;
		}

		Weak = Target;
	}

	CoverageGC::CollectGarbageNow();

	return Weak.IsStale() && !Weak.IsExplicitlyNull();
}

bool ReleasedTargetBecomesInvalid()
{
	TWeakObjectPtr<UObject> Weak;

	{
		UObject Target = NewObject(GetTransientPackage(), UTWeakObjectPtrInvalidationObject::StaticClass(), FName("TWeakObjInvalid_Target"), true);
		if (Target == nullptr)
		{
			return false;
		}

		Weak = Target;
		if (!Weak.IsValid() || Weak.Get() != Target)
		{
			return false;
		}
	}

	CoverageGC::CollectGarbageNow();

	return !Weak.IsValid() && Weak.Get() == nullptr;
}

bool WeakReferenceDoesNotKeepTargetAlive()
{
	TWeakObjectPtr<UObject> Weak;

	{
		UObject Target = NewObject(GetTransientPackage(), UTWeakObjectPtrInvalidationObject::StaticClass(), FName("TWeakObjInvalid_Reach"), true);
		if (Target == nullptr)
		{
			return false;
		}

		Weak = Target;
	}

	CoverageGC::CollectGarbageNow();

	return Weak.Get() == nullptr && !Weak.IsValid();
}

bool Verify_LifetimeAndInvalidation()
{
	if (!HandClearedIsExplicitlyNull()) return false;
	if (!InvalidatedIsNotExplicitlyNull()) return false;
	if (!InvalidatedIsStaleNotExplicitlyNull()) return false;
	if (!ReleasedTargetBecomesInvalid()) return false;
	if (!WeakReferenceDoesNotKeepTargetAlive()) return false;
	return true;
}
/** @end */
