/**
 * @summary TObjectPtr construction, assignment, access, equality, and parameter-direction tests.
 * @topic Containers, TObjectPtr, GameHost, Positive, UObject, BasicAndAccess
 */

/**
 * @begin ConstructionAndAssign
 * @summary TObjectPtr default null, assignment, copy construction, and independence.
 */
bool DefaultConstructionIsNull()
{
	TObjectPtr<UObject> Ptr;
	return Ptr.Get() == nullptr;
}

UCLASS()
class UTObjectPtrAssignObjectStoresTarget : UObject
{
}

bool AssignObjectStoresTarget()
{
	UObject Target = NewObject(GetTransientPackage(), UTObjectPtrAssignObjectStoresTarget::StaticClass(), FName("TObjPtrAssign_First"), true);
	if (Target == nullptr)
	{
		return false;
	}

	TObjectPtr<UObject> Ptr;
	if (Ptr.Get() != nullptr)
	{
		return false;
	}

	Ptr = Target;
	return Ptr.Get() == Target && Ptr.Get() != nullptr;
}

UCLASS()
class UTObjectPtrAssignNullptrTarget : UObject
{
}

bool AssignNullptrClearsTarget()
{
	UObject Target = NewObject(GetTransientPackage(), UTObjectPtrAssignNullptrTarget::StaticClass(), FName("TObjPtrAssign_Clear"), true);
	if (Target == nullptr)
	{
		return false;
	}

	TObjectPtr<UObject> Ptr;
	Ptr = Target;
	if (Ptr.Get() != Target)
	{
		return false;
	}

	Ptr = nullptr;
	return Ptr.Get() == nullptr;
}

UCLASS()
class UTObjectPtrReassignTarget : UObject
{
}

bool ReassignReplacesTarget()
{
	UObject First = NewObject(GetTransientPackage(), UTObjectPtrReassignTarget::StaticClass(), FName("TObjPtrAssign_Re0"), true);
	UObject Second = NewObject(GetTransientPackage(), UTObjectPtrReassignTarget::StaticClass(), FName("TObjPtrAssign_Re1"), true);
	if (First == nullptr || Second == nullptr || First == Second)
	{
		return false;
	}

	TObjectPtr<UObject> Ptr;
	Ptr = First;
	if (Ptr.Get() != First)
	{
		return false;
	}

	Ptr = Second;
	return Ptr.Get() == Second && Ptr.Get() != First;
}

UCLASS()
class UTObjectPtrCopyConstructTarget : UObject
{
}

bool CopyConstructFromPointer()
{
	UObject Target = NewObject(GetTransientPackage(), UTObjectPtrCopyConstructTarget::StaticClass(), FName("TObjPtrCopy_Source"), true);
	if (Target == nullptr)
	{
		return false;
	}

	TObjectPtr<UObject> Source;
	Source = Target;
	TObjectPtr<UObject> Copied(Source);
	return Copied.Get() == Target && Copied == Source;
}

UCLASS()
class UTObjectPtrAssignPointerCopyTarget : UObject
{
}

bool AssignPointerCopiesTargetAndStaysIndependent()
{
	UObject First = NewObject(GetTransientPackage(), UTObjectPtrAssignPointerCopyTarget::StaticClass(), FName("TObjPtrAssign_Copy0"), true);
	UObject Second = NewObject(GetTransientPackage(), UTObjectPtrAssignPointerCopyTarget::StaticClass(), FName("TObjPtrAssign_Copy1"), true);
	if (First == nullptr || Second == nullptr || First == Second)
	{
		return false;
	}

	TObjectPtr<UObject> Source;
	Source = First;

	TObjectPtr<UObject> Dest;
	Dest = Source;
	if (Dest.Get() != First || Dest != Source)
	{
		return false;
	}

	Source = Second;
	return Dest.Get() == First && Source.Get() == Second && Dest != Source;
}

bool Verify_ConstructionAndAssign()
{
	if (!DefaultConstructionIsNull()) return false;
	if (!AssignObjectStoresTarget()) return false;
	if (!AssignNullptrClearsTarget()) return false;
	if (!ReassignReplacesTarget()) return false;
	if (!CopyConstructFromPointer()) return false;
	if (!AssignPointerCopiesTargetAndStaysIndependent()) return false;
	return true;
}
/** @end */

/**
 * @begin AccessAndEquality
 * @summary TObjectPtr Get, implicit conversion, and equality comparisons.
 */
UCLASS()
class UTObjectPtrGetAssignedTarget : UObject
{
}

bool GetReturnsTheAssignedObject()
{
	UObject Target = NewObject(GetTransientPackage(), UTObjectPtrGetAssignedTarget::StaticClass(), FName("TObjPtrValid_Get"), true);
	if (Target == nullptr)
	{
		return false;
	}

	TObjectPtr<UObject> Ptr;
	Ptr = Target;
	return Ptr.Get() == Target && Ptr.Get() == Ptr.Get();
}

UCLASS()
class UTObjectPtrImplicitConversionTarget : UObject
{
}

bool ImplicitConversionReturnsTarget()
{
	UObject Target = NewObject(GetTransientPackage(), UTObjectPtrImplicitConversionTarget::StaticClass(), FName("TObjPtrAssign_Conv"), true);
	if (Target == nullptr)
	{
		return false;
	}

	TObjectPtr<UObject> Ptr;
	Ptr = Target;
	UObject Resolved = Ptr;
	return Resolved == Target;
}

bool NullEqualsNull()
{
	TObjectPtr<UObject> Left;
	TObjectPtr<UObject> Right;
	return Left == Right && Left.Get() == nullptr && Right.Get() == nullptr;
}

UCLASS()
class UTObjectPtrEqualsHeldTarget : UObject
{
}

bool PointerEqualsHeldObjectOnlyWhenSet()
{
	UObject Target = NewObject(GetTransientPackage(), UTObjectPtrEqualsHeldTarget::StaticClass(), FName("TObjPtrValid_Eq"), true);
	if (Target == nullptr)
	{
		return false;
	}

	TObjectPtr<UObject> Null;
	TObjectPtr<UObject> Set;
	Set = Target;

	return !(Null == Target) && Set == Target;
}

UCLASS()
class UTObjectPtrDifferentTargets : UObject
{
}

bool PointersToDifferentTargetsAreUnequal()
{
	UObject First = NewObject(GetTransientPackage(), UTObjectPtrDifferentTargets::StaticClass(), FName("TObjPtrValid_Diff0"), true);
	UObject Second = NewObject(GetTransientPackage(), UTObjectPtrDifferentTargets::StaticClass(), FName("TObjPtrValid_Diff1"), true);
	if (First == nullptr || Second == nullptr || First == Second)
	{
		return false;
	}

	TObjectPtr<UObject> Left;
	TObjectPtr<UObject> Right;
	Left = First;
	Right = Second;
	return Left != Right;
}

UCLASS()
class UTObjectPtrSameTarget : UObject
{
}

bool PointersToSameTargetAreEqualAndIndependent()
{
	UObject Target = NewObject(GetTransientPackage(), UTObjectPtrSameTarget::StaticClass(), FName("TObjPtrValid_Shared"), true);
	if (Target == nullptr)
	{
		return false;
	}

	TObjectPtr<UObject> First;
	TObjectPtr<UObject> Second;
	First = Target;
	Second = Target;
	if (First != Second)
	{
		return false;
	}

	Second = nullptr;
	return First.Get() == Target && Second.Get() == nullptr && First != Second;
}

bool Verify_AccessAndEquality()
{
	if (!GetReturnsTheAssignedObject()) return false;
	if (!ImplicitConversionReturnsTarget()) return false;
	if (!NullEqualsNull()) return false;
	if (!PointerEqualsHeldObjectOnlyWhenSet()) return false;
	if (!PointersToDifferentTargetsAreUnequal()) return false;
	if (!PointersToSameTargetAreEqualAndIndependent()) return false;
	return true;
}
/** @end */

/**
 * @begin ParamDirections
 * @summary TObjectPtr const&, out&, and inout& parameter passing.
 */
UCLASS()
class UTObjectPtrFillObject : UObject
{
}

void FillOut(TObjectPtr<UObject>& Result)
{
	Result = NewObject(GetTransientPackage(), UTObjectPtrFillObject::StaticClass(), FName("TObjPtrAssign_Fill"), true);
}

bool FillWithNewObject()
{
	TObjectPtr<UObject> Ptr;
	FillOut(Ptr);
	return Ptr.Get() != nullptr;
}

UCLASS()
class UTObjectPtrReadAssignedTarget : UObject
{
}

bool ReadIn(const TObjectPtr<UObject>& Value)
{
	return Value.Get() != nullptr;
}

bool ReadAssignedTarget()
{
	UObject Target = NewObject(GetTransientPackage(), UTObjectPtrReadAssignedTarget::StaticClass(), FName("TObjPtrAssign_Read"), true);
	if (Target == nullptr)
	{
		return false;
	}

	TObjectPtr<UObject> Ptr;
	Ptr = Target;
	return ReadIn(Ptr) && Ptr.Get() == Target;
}

UCLASS()
class UTObjectPtrReplaceObject : UObject
{
}

void ReplaceInOut(TObjectPtr<UObject>& Value)
{
	Value = NewObject(GetTransientPackage(), UTObjectPtrReplaceObject::StaticClass(), FName("TObjPtrAssign_Replace"), true);
}

bool ReplaceTarget()
{
	UObject First = NewObject(GetTransientPackage(), UTObjectPtrReplaceObject::StaticClass(), FName("TObjPtrAssign_ReplaceFirst"), true);
	if (First == nullptr)
	{
		return false;
	}

	TObjectPtr<UObject> Ptr;
	Ptr = First;
	ReplaceInOut(Ptr);
	return Ptr.Get() != nullptr && Ptr.Get() != First;
}

bool Verify_ParamDirections()
{
	if (!FillWithNewObject()) return false;
	if (!ReadAssignedTarget()) return false;
	if (!ReplaceTarget()) return false;
	return true;
}
/** @end */
