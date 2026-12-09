/**
 * @summary TObjectPtr UPROPERTY initialization, isolation, clearing, actor assignment, and GC retention tests.
 * @topic Containers, TObjectPtr, GameHost, Positive, UObject, Properties
 */

/**
 * @begin ObjectProperties
 * @summary TObjectPtr UPROPERTY lifecycle and strong reference semantics.
 */
UCLASS()
class UTObjectPtrStartNullObject : UObject
{
}

UCLASS()
class UTObjectPtrStartNullHolder : UObject
{
	UPROPERTY()
	TObjectPtr<UObject> ObjectRef;

	UPROPERTY()
	TObjectPtr<UObject> TypedRef;

	UPROPERTY()
	TObjectPtr<AActor> ActorRef;
}

bool ObjectPropertiesStartNull()
{
	UTObjectPtrStartNullHolder Holder = Cast<UTObjectPtrStartNullHolder>(
		NewObject(GetTransientPackage(), UTObjectPtrStartNullHolder::StaticClass(), FName("TObjPtrProp_Unset"), true));
	if (Holder == nullptr)
	{
		return false;
	}

	return Holder.ObjectRef.Get() == nullptr
		&& Holder.TypedRef.Get() == nullptr
		&& Holder.ActorRef.Get() == nullptr;
}

UCLASS()
class UTObjectPtrKeepsTargetObject : UObject
{
}

UCLASS()
class UTObjectPtrKeepsTargetHolder : UObject
{
	UPROPERTY()
	TObjectPtr<UObject> TypedRef;
}

bool ObjectPropertyKeepsTarget()
{
	UTObjectPtrKeepsTargetHolder Holder = Cast<UTObjectPtrKeepsTargetHolder>(
		NewObject(GetTransientPackage(), UTObjectPtrKeepsTargetHolder::StaticClass(), FName("TObjPtrProp_Set"), true));
	if (Holder == nullptr)
	{
		return false;
	}

	UObject Target = NewObject(GetTransientPackage(), UTObjectPtrKeepsTargetObject::StaticClass(), FName("TObjPtrProp_Target"), true);
	if (Target == nullptr)
	{
		return false;
	}

	Holder.TypedRef = Target;
	return Holder.TypedRef.Get() == Target;
}

UCLASS()
class UTObjectPtrPerInstanceObject : UObject
{
}

UCLASS()
class UTObjectPtrPerInstanceHolder : UObject
{
	UPROPERTY()
	TObjectPtr<UObject> TypedRef;
}

bool ObjectPropertiesArePerInstance()
{
	UTObjectPtrPerInstanceHolder First = Cast<UTObjectPtrPerInstanceHolder>(
		NewObject(GetTransientPackage(), UTObjectPtrPerInstanceHolder::StaticClass(), FName("TObjPtrProp_First"), true));
	UTObjectPtrPerInstanceHolder Second = Cast<UTObjectPtrPerInstanceHolder>(
		NewObject(GetTransientPackage(), UTObjectPtrPerInstanceHolder::StaticClass(), FName("TObjPtrProp_Second"), true));
	if (First == nullptr || Second == nullptr || First == Second)
	{
		return false;
	}

	First.TypedRef = NewObject(GetTransientPackage(), UTObjectPtrPerInstanceObject::StaticClass(), FName("TObjPtrProp_Shared"), true);
	return First.TypedRef.Get() != nullptr && Second.TypedRef.Get() == nullptr;
}

UCLASS()
class UTObjectPtrClearPropertyObject : UObject
{
}

UCLASS()
class UTObjectPtrClearPropertyHolder : UObject
{
	UPROPERTY()
	TObjectPtr<UObject> TypedRef;
}

bool ClearingObjectPropertyReturnsToNull()
{
	UTObjectPtrClearPropertyHolder Holder = Cast<UTObjectPtrClearPropertyHolder>(
		NewObject(GetTransientPackage(), UTObjectPtrClearPropertyHolder::StaticClass(), FName("TObjPtrProp_Clear"), true));
	if (Holder == nullptr)
	{
		return false;
	}

	Holder.TypedRef = NewObject(GetTransientPackage(), UTObjectPtrClearPropertyObject::StaticClass(), FName("TObjPtrProp_ClearTarget"), true);
	if (Holder.TypedRef.Get() == nullptr)
	{
		return false;
	}

	Holder.TypedRef = nullptr;
	return Holder.TypedRef.Get() == nullptr;
}

UCLASS()
class UTObjectPtrActorHolder : UObject
{
	UPROPERTY()
	TObjectPtr<AActor> ActorRef;
}

bool PropertyActorAssign()
{
	UTObjectPtrActorHolder Holder = Cast<UTObjectPtrActorHolder>(
		NewObject(GetTransientPackage(), UTObjectPtrActorHolder::StaticClass(), FName("TObjPtrActor_Holder"), true));
	if (Holder == nullptr)
	{
		return false;
	}

	AActor LiveCdo = TSubclassOf<AActor>(AActor::StaticClass()).GetDefaultObject();
	if (LiveCdo == nullptr)
	{
		return false;
	}

	Holder.ActorRef = LiveCdo;
	return Holder.ActorRef.Get() == LiveCdo;
}

UCLASS()
class UTObjectPtrKeepsAliveObject : UObject
{
}

UCLASS()
class UTObjectPtrKeepsAliveHolder : UObject
{
	UPROPERTY()
	TObjectPtr<UObject> TypedRef;
}

bool StrongPropertyKeepsTargetAlive()
{
	UTObjectPtrKeepsAliveHolder Holder = Cast<UTObjectPtrKeepsAliveHolder>(
		NewObject(GetTransientPackage(), UTObjectPtrKeepsAliveHolder::StaticClass(), FName("TObjPtrProp_Reach"), true));
	if (Holder == nullptr)
	{
		return false;
	}

	Holder.TypedRef = NewObject(GetTransientPackage(), UTObjectPtrKeepsAliveObject::StaticClass(), FName("TObjPtrProp_ReachTarget"), true);
	if (Holder.TypedRef.Get() == nullptr)
	{
		return false;
	}

	CoverageGC::CollectGarbageNow();

	return Holder.TypedRef.Get() != nullptr;
}

bool Verify_ObjectProperties()
{
	if (!ObjectPropertiesStartNull()) return false;
	if (!ObjectPropertyKeepsTarget()) return false;
	if (!ObjectPropertiesArePerInstance()) return false;
	if (!ClearingObjectPropertyReturnsToNull()) return false;
	if (!PropertyActorAssign()) return false;
	if (!StrongPropertyKeepsTargetAlive()) return false;
	return true;
}
/** @end */
