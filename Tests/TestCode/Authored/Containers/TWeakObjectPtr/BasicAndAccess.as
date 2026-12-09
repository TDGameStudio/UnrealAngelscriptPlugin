/**
 * @summary TWeakObjectPtr construction, assignment, validity, and equality tests.
 * @topic Containers, TWeakObjectPtr, GameHost, Positive, UObject, BasicAndAccess
 */

/**
 * @begin ConstructionAndAssign
 * @summary TWeakObjectPtr default null, assignment, copy construction, and implicit conversion.
 */
UCLASS()
class UTWeakObjectPtrAssignObject : UObject
{
}

bool DefaultConstructionIsNull()
{
	TWeakObjectPtr<UObject> Weak;
	return Weak.Get() == nullptr && !Weak.IsValid();
}

bool DefaultConstructionIsExplicitlyNullNotStale()
{
	TWeakObjectPtr<UObject> Weak;
	return Weak.IsExplicitlyNull() && !Weak.IsStale();
}

UCLASS()
class UTWeakObjectPtrEmptyConstructionObject : UObject
{
}

bool DefaultConstructionCopyIndependence()
{
	UObject Target = NewObject(GetTransientPackage(), UTWeakObjectPtrEmptyConstructionObject::StaticClass(), FName("TWeakObjEmpty_First"), true);
	if (Target == nullptr)
	{
		return false;
	}

	TWeakObjectPtr<UObject> First;
	TWeakObjectPtr<UObject> Second;
	First = Target;
	return First.IsValid() && !Second.IsValid();
}

bool AssigningNullptrIsExplicitlyNull()
{
	TWeakObjectPtr<UObject> Weak;
	Weak = nullptr;
	return !Weak.IsValid() && Weak.IsExplicitlyNull();
}

bool AssignObjectMakesValid()
{
	UObject Target = NewObject(GetTransientPackage(), UTWeakObjectPtrAssignObject::StaticClass(), FName("TWeakObjAssign_First"), true);
	if (Target == nullptr)
	{
		return false;
	}

	TWeakObjectPtr<UObject> Weak;
	if (Weak.IsValid())
	{
		return false;
	}

	Weak = Target;
	return Weak.IsValid() && Weak.Get() == Target;
}

bool AssignPointerCopiesTarget()
{
	UObject Target = NewObject(GetTransientPackage(), UTWeakObjectPtrAssignObject::StaticClass(), FName("TWeakObjAssign_Copy"), true);
	if (Target == nullptr)
	{
		return false;
	}

	TWeakObjectPtr<UObject> Source;
	Source = Target;

	TWeakObjectPtr<UObject> Dest;
	Dest = Source;
	return Dest.IsValid()
		&& Dest.Get() == Target
		&& Dest == Source;
}

bool CopyConstructFromPointer()
{
	UObject Target = NewObject(GetTransientPackage(), UTWeakObjectPtrAssignObject::StaticClass(), FName("TWeakObjAssign_Ctor"), true);
	if (Target == nullptr)
	{
		return false;
	}

	TWeakObjectPtr<UObject> Source;
	Source = Target;
	TWeakObjectPtr<UObject> Copy = TWeakObjectPtr<UObject>(Source);
	return Copy.IsValid()
		&& Copy.Get() == Target
		&& Copy == Source;
}

bool ImplicitConversionReturnsTarget()
{
	UObject Target = NewObject(GetTransientPackage(), UTWeakObjectPtrAssignObject::StaticClass(), FName("TWeakObjAssign_Conv"), true);
	if (Target == nullptr)
	{
		return false;
	}

	TWeakObjectPtr<UObject> Weak;
	Weak = Target;
	return Weak == Target;
}

bool ReadAssignedTarget()
{
	UObject Target = NewObject(GetTransientPackage(), UTWeakObjectPtrAssignObject::StaticClass(), FName("TWeakObjAssign_Read"), true);
	if (Target == nullptr)
	{
		return false;
	}

	TWeakObjectPtr<UObject> Weak;
	Weak = Target;
	UObject Read = Weak.Get();
	return Read == Target && Weak.IsValid();
}

bool ReassignReplacesTarget()
{
	UObject First = NewObject(GetTransientPackage(), UTWeakObjectPtrAssignObject::StaticClass(), FName("TWeakObjAssign_Re_0"), true);
	UObject Second = NewObject(GetTransientPackage(), UTWeakObjectPtrAssignObject::StaticClass(), FName("TWeakObjAssign_Re_1"), true);
	if (First == nullptr || Second == nullptr || First == Second)
	{
		return false;
	}

	TWeakObjectPtr<UObject> Weak;
	Weak = First;
	if (Weak.Get() != First)
	{
		return false;
	}

	Weak = Second;
	return Weak.IsValid() && Weak.Get() == Second && Weak.Get() != First;
}

bool Verify_ConstructionAndAssign()
{
	if (!DefaultConstructionIsNull()) return false;
	if (!DefaultConstructionIsExplicitlyNullNotStale()) return false;
	if (!DefaultConstructionCopyIndependence()) return false;
	if (!AssigningNullptrIsExplicitlyNull()) return false;
	if (!AssignObjectMakesValid()) return false;
	if (!AssignPointerCopiesTarget()) return false;
	if (!CopyConstructFromPointer()) return false;
	if (!ImplicitConversionReturnsTarget()) return false;
	if (!ReadAssignedTarget()) return false;
	if (!ReassignReplacesTarget()) return false;
	return true;
}
/** @end */

/**
 * @begin ValidityAndEquality
 * @summary TWeakObjectPtr live validity, clearing, and equality independence.
 */
UCLASS()
class UTWeakObjectPtrValidityObject : UObject
{
}

bool ClearingLiveTargetReturnsToExplicitNull()
{
	UObject Target = NewObject(GetTransientPackage(), UTWeakObjectPtrValidityObject::StaticClass(), FName("TWeakObjValid_Clear"), true);
	if (Target == nullptr)
	{
		return false;
	}

	TWeakObjectPtr<UObject> Weak;
	Weak = Target;
	if (!Weak.IsValid())
	{
		return false;
	}

	Weak = nullptr;
	return !Weak.IsValid()
		&& Weak.Get() == nullptr
		&& Weak.IsExplicitlyNull();
}

bool LiveTargetIsValidNotStale()
{
	UObject Target = NewObject(GetTransientPackage(), UTWeakObjectPtrValidityObject::StaticClass(), FName("TWeakObjValid_Live"), true);
	if (Target == nullptr)
	{
		return false;
	}

	TWeakObjectPtr<UObject> Weak;
	Weak = Target;
	return Weak.IsValid()
		&& !Weak.IsStale()
		&& !Weak.IsExplicitlyNull();
}

bool PointersToSameTargetAreEqualAndIndependent()
{
	UObject Target = NewObject(GetTransientPackage(), UTWeakObjectPtrValidityObject::StaticClass(), FName("TWeakObjValid_Shared"), true);
	if (Target == nullptr)
	{
		return false;
	}

	TWeakObjectPtr<UObject> First;
	TWeakObjectPtr<UObject> Second;
	First = Target;
	Second = Target;
	if (First != Second)
	{
		return false;
	}

	Second = nullptr;
	return First.IsValid() && !Second.IsValid() && First != Second;
}

bool Verify_ValidityAndEquality()
{
	if (!ClearingLiveTargetReturnsToExplicitNull()) return false;
	if (!LiveTargetIsValidNotStale()) return false;
	if (!PointersToSameTargetAreEqualAndIndependent()) return false;
	return true;
}
/** @end */
