/**
 * @summary TSubclassOf construction, assignment, hierarchy queries, and CDO access tests.
 * @topic Containers, TSubclassOf, GameHost, Positive, UObject, BasicAndAccess
 */

/**
 * @begin ConstructionAndAssign
 * @summary TSubclassOf default null, assignment, Set, copy construction, and implicit conversion.
 */
bool DefaultConstructionIsNull()
{
	TSubclassOf<UObject> Class;
	return Class.Get() == nullptr && !Class.IsValid();
}

UCLASS()
class UDefaultCopyIndependenceObject : UObject
{
}

bool DefaultConstructionCopyIndependence()
{
	TSubclassOf<UObject> First;
	TSubclassOf<UObject> Second;
	First = UDefaultCopyIndependenceObject::StaticClass();
	return First.IsValid() && !Second.IsValid();
}

UCLASS()
class UAssignClassMakesValidObject : UObject
{
}

bool AssignClassMakesValid()
{
	TSubclassOf<UObject> Class;
	if (Class.IsValid())
	{
		return false;
	}

	UClass Expected = UAssignClassMakesValidObject::StaticClass();
	Class = Expected;
	return Class.IsValid() && Class.Get() == Expected;
}

UCLASS()
class UDerivedIntoBaseObject : UObject
{
}

UCLASS()
class UDerivedIntoBaseChild : UDerivedIntoBaseObject
{
}

bool AssignDerivedClassIntoBaseHolder()
{
	TSubclassOf<UObject> Class;
	UClass Derived = UDerivedIntoBaseChild::StaticClass();
	Class = Derived;
	return Class.IsValid() && Class.Get() == Derived;
}

UCLASS()
class UHolderCopyFirstObject : UObject
{
}

UCLASS()
class UHolderCopySecondObject : UObject
{
}

bool AssignHolderCopiesClassAndStaysIndependent()
{
	TSubclassOf<UObject> Source;
	UClass First = UHolderCopyFirstObject::StaticClass();
	UClass Second = UHolderCopySecondObject::StaticClass();
	if (First == Second)
	{
		return false;
	}

	Source = First;
	TSubclassOf<UObject> Dest;
	Dest = Source;
	if (!Dest.IsValid() || Dest.Get() != First || Dest != Source)
	{
		return false;
	}

	Source = Second;
	return Dest.Get() == First && Source.Get() == Second && Dest != Source;
}

UCLASS()
class UAssignNullptrClearsObject : UObject
{
}

bool AssignNullptrClearsHolder()
{
	TSubclassOf<UObject> Class;
	Class = UAssignNullptrClearsObject::StaticClass();
	if (!Class.IsValid())
	{
		return false;
	}

	Class = nullptr;
	return !Class.IsValid() && Class.Get() == nullptr;
}

UCLASS()
class UCopyConstructFromHolderObject : UObject
{
}

bool CopyConstructFromHolder()
{
	TSubclassOf<UObject> Source;
	UClass Expected = UCopyConstructFromHolderObject::StaticClass();
	Source = Expected;
	TSubclassOf<UObject> Copy = Source;
	return Copy.IsValid() && Copy.Get() == Expected && Source.Get() == Expected;
}

UCLASS()
class USetStoresClassObject : UObject
{
}

bool SetStoresClass()
{
	TSubclassOf<UObject> Class;
	UClass Expected = USetStoresClassObject::StaticClass();
	Class = Expected;
	return Class.IsValid() && Class.Get() == Expected;
}

UCLASS()
class UReadAssignedClassObject : UObject
{
}

bool ReadAssignedClass()
{
	TSubclassOf<UObject> Class;
	UClass Expected = UReadAssignedClassObject::StaticClass();
	Class = Expected;
	return Class.IsValid() && Class.Get() == Expected;
}

UCLASS()
class UImplicitConversionObject : UObject
{
}

bool ImplicitConversionReturnsClass()
{
	TSubclassOf<UObject> Class;
	UClass Expected = UImplicitConversionObject::StaticClass();
	Class = Expected;
	return Class == Expected;
}

bool Verify_ConstructionAndAssign()
{
	if (!DefaultConstructionIsNull()) return false;
	if (!DefaultConstructionCopyIndependence()) return false;
	if (!AssignClassMakesValid()) return false;
	if (!AssignDerivedClassIntoBaseHolder()) return false;
	if (!AssignHolderCopiesClassAndStaysIndependent()) return false;
	if (!AssignNullptrClearsHolder()) return false;
	if (!CopyConstructFromHolder()) return false;
	if (!SetStoresClass()) return false;
	if (!ReadAssignedClass()) return false;
	if (!ImplicitConversionReturnsClass()) return false;
	return true;
}
/** @end */

/**
 * @begin HierarchyAndCdo
 * @summary TSubclassOf IsChildOf hierarchy queries and GetDefaultObject CDO access.
 */
UCLASS()
class UClassIsChildOfItselfObject : UObject
{
}

bool ClassIsChildOfItself()
{
	TSubclassOf<UObject> Class;
	Class = UClassIsChildOfItselfObject::StaticClass();
	return Class.IsChildOf(UClassIsChildOfItselfObject::StaticClass());
}

UCLASS()
class UDerivedIsChildBase : UObject
{
}

UCLASS()
class UDerivedIsChildDerived : UDerivedIsChildBase
{
}

bool DerivedIsChildOfBase()
{
	TSubclassOf<UObject> Class;
	Class = UDerivedIsChildDerived::StaticClass();
	return Class.IsChildOf(UDerivedIsChildBase::StaticClass());
}

UCLASS()
class UUnrelatedNotChildBase : UObject
{
}

UCLASS()
class UUnrelatedNotChildOther : UObject
{
}

bool UnrelatedClassIsNotChildOfBase()
{
	TSubclassOf<UObject> Class;
	Class = UUnrelatedNotChildOther::StaticClass();
	return Class.IsValid()
		&& !Class.IsChildOf(UUnrelatedNotChildBase::StaticClass());
}

UCLASS()
class UIsChildOfNullptrObject : UObject
{
}

bool IsChildOfNullptrIsFalse()
{
	TSubclassOf<UObject> Class;
	Class = UIsChildOfNullptrObject::StaticClass();
	return !Class.IsChildOf(nullptr);
}

bool NullIsChildOfNothing()
{
	TSubclassOf<UObject> Class;
	return !Class.IsChildOf(UObject::StaticClass());
}

UCLASS()
class UHeldClassCdoBase : UObject
{
}

UCLASS()
class UHeldClassCdoDerived : UHeldClassCdoBase
{
}

bool GetDefaultObjectIsOfHeldClass()
{
	TSubclassOf<UObject> Class;
	Class = UHeldClassCdoDerived::StaticClass();

	UObject Cdo = Class.GetDefaultObject();
	return Cdo != nullptr && Cast<UHeldClassCdoDerived>(Cdo) != nullptr;
}

UCLASS()
class UStableCdoObject : UObject
{
}

bool GetDefaultObjectReturnsStableCdo()
{
	TSubclassOf<UObject> Class;
	Class = UStableCdoObject::StaticClass();

	UObject First = Class.GetDefaultObject();
	UObject Second = Class.GetDefaultObject();
	return First != nullptr && First == Second;
}

bool NullGetDefaultObjectIsNull()
{
	TSubclassOf<UObject> Class;
	return Class.GetDefaultObject() == nullptr;
}

bool Verify_HierarchyAndCdo()
{
	if (!ClassIsChildOfItself()) return false;
	if (!DerivedIsChildOfBase()) return false;
	if (!UnrelatedClassIsNotChildOfBase()) return false;
	if (!IsChildOfNullptrIsFalse()) return false;
	if (!NullIsChildOfNothing()) return false;
	if (!GetDefaultObjectIsOfHeldClass()) return false;
	if (!GetDefaultObjectReturnsStableCdo()) return false;
	if (!NullGetDefaultObjectIsNull()) return false;
	return true;
}
/** @end */
