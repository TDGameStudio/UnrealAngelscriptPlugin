/**
 * @summary TSubclassOf UPROPERTY initialization, isolation, factory usage, and clearing tests.
 * @topic Containers, TSubclassOf, GameHost, Positive, UObject, Properties
 */

/**
 * @begin SubclassProperties
 * @summary TSubclassOf UPROPERTY lifecycle, factory construction, and clearing.
 */
UCLASS()
class AActorClassPropertyAssignActor : AActor
{
}

UCLASS()
class UActorClassPropertyAssignHolder : UObject
{
	UPROPERTY()
	TSubclassOf<AActor> ActorClass;
}

bool ActorClassPropertyAssign()
{
	UActorClassPropertyAssignHolder Holder = Cast<UActorClassPropertyAssignHolder>(NewObject(GetTransientPackage(), UActorClassPropertyAssignHolder::StaticClass(), FName("ActorClassPropertyAssignHolder"), true));
	if (Holder == nullptr)
	{
		return false;
	}

	UClass Expected = AActorClassPropertyAssignActor::StaticClass();
	Holder.ActorClass = Expected;
	return Holder.ActorClass.IsValid() && Holder.ActorClass.Get() == Expected;
}

UCLASS()
class USubclassPropsStartNullBase : UObject
{
}

UCLASS()
class USubclassPropsStartNullHolder : UObject
{
	UPROPERTY()
	TSubclassOf<UObject> ObjectClass;

	UPROPERTY()
	TSubclassOf<UObject> BaseClass;

	UPROPERTY()
	TSubclassOf<AActor> ActorClass;
}

bool SubclassPropertiesStartNull()
{
	USubclassPropsStartNullHolder Holder = Cast<USubclassPropsStartNullHolder>(NewObject(GetTransientPackage(), USubclassPropsStartNullHolder::StaticClass(), FName("SubclassPropsStartNull"), true));
	if (Holder == nullptr)
	{
		return false;
	}

	return !Holder.ObjectClass.IsValid() && Holder.ObjectClass.Get() == nullptr
		&& !Holder.BaseClass.IsValid() && Holder.BaseClass.Get() == nullptr
		&& !Holder.ActorClass.IsValid() && Holder.ActorClass.Get() == nullptr;
}

UCLASS()
class UPerInstancePropertyObject : UObject
{
}

UCLASS()
class UPerInstancePropertyHolder : UObject
{
	UPROPERTY()
	TSubclassOf<UObject> ObjectClass;
}

bool SubclassPropertiesArePerInstance()
{
	UPerInstancePropertyHolder First = Cast<UPerInstancePropertyHolder>(NewObject(GetTransientPackage(), UPerInstancePropertyHolder::StaticClass(), FName("PerInstancePropertyFirst"), true));
	UPerInstancePropertyHolder Second = Cast<UPerInstancePropertyHolder>(NewObject(GetTransientPackage(), UPerInstancePropertyHolder::StaticClass(), FName("PerInstancePropertySecond"), true));
	if (First == nullptr || Second == nullptr || First == Second)
	{
		return false;
	}

	First.ObjectClass = UPerInstancePropertyObject::StaticClass();
	return First.ObjectClass.IsValid() && !Second.ObjectClass.IsValid();
}

UCLASS()
class UKeepsHierarchyBase : UObject
{
}

UCLASS()
class UKeepsHierarchyDerived : UKeepsHierarchyBase
{
}

UCLASS()
class UKeepsHierarchyHolder : UObject
{
	UPROPERTY()
	TSubclassOf<UObject> BaseClass;
}

bool SubclassPropertyKeepsClassAndHierarchy()
{
	UKeepsHierarchyHolder Holder = Cast<UKeepsHierarchyHolder>(NewObject(GetTransientPackage(), UKeepsHierarchyHolder::StaticClass(), FName("KeepsHierarchyHolder"), true));
	if (Holder == nullptr)
	{
		return false;
	}

	UClass Derived = UKeepsHierarchyDerived::StaticClass();
	Holder.BaseClass = Derived;

	return Holder.BaseClass.IsValid()
		&& Holder.BaseClass.Get() == Derived
		&& Holder.BaseClass.IsChildOf(UKeepsHierarchyBase::StaticClass());
}

UCLASS()
class UFactoryPropertyDerived : UObject
{
}

UCLASS()
class UFactoryPropertyHolder : UObject
{
	UPROPERTY()
	TSubclassOf<UObject> ObjectClass;
}

bool SubclassPropertyActsAsFactory()
{
	UFactoryPropertyHolder Holder = Cast<UFactoryPropertyHolder>(NewObject(GetTransientPackage(), UFactoryPropertyHolder::StaticClass(), FName("FactoryPropertyHolder"), true));
	if (Holder == nullptr)
	{
		return false;
	}

	Holder.ObjectClass = UFactoryPropertyDerived::StaticClass();

	UObject Produced = NewObject(GetTransientPackage(), Holder.ObjectClass, FName("FactoryPropertyProduced"), true);
	return Produced != nullptr
		&& Cast<UFactoryPropertyDerived>(Produced) != nullptr;
}

UCLASS()
class UClearingHierarchyBase : UObject
{
}

UCLASS()
class UClearingHierarchyDerived : UClearingHierarchyBase
{
}

UCLASS()
class UClearingHierarchyHolder : UObject
{
	UPROPERTY()
	TSubclassOf<UObject> BaseClass;
}

bool ClearingSubclassPropertyInvalidatesHierarchy()
{
	UClearingHierarchyHolder Holder = Cast<UClearingHierarchyHolder>(NewObject(GetTransientPackage(), UClearingHierarchyHolder::StaticClass(), FName("ClearingHierarchyHolder"), true));
	if (Holder == nullptr)
	{
		return false;
	}

	Holder.BaseClass = UClearingHierarchyDerived::StaticClass();
	if (!Holder.BaseClass.IsChildOf(UClearingHierarchyBase::StaticClass()))
	{
		return false;
	}

	Holder.BaseClass = nullptr;
	return !Holder.BaseClass.IsValid()
		&& Holder.BaseClass.Get() == nullptr
		&& !Holder.BaseClass.IsChildOf(UClearingHierarchyBase::StaticClass());
}

bool Verify_SubclassProperties()
{
	if (!ActorClassPropertyAssign()) return false;
	if (!SubclassPropertiesStartNull()) return false;
	if (!SubclassPropertiesArePerInstance()) return false;
	if (!SubclassPropertyKeepsClassAndHierarchy()) return false;
	if (!SubclassPropertyActsAsFactory()) return false;
	if (!ClearingSubclassPropertyInvalidatesHierarchy()) return false;
	return true;
}
/** @end */
