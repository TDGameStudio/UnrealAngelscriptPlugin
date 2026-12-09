/**
 * @summary Pure value TOptional construction, copy assignment, and value semantics tests.
 * @topic Containers, TOptional, GameHost, Positive, JIT, IsolatedEngine, ConstructionAndAssign
 */

/**
 * @begin EmptyConstruction
 * @summary Default-constructed TOptional starts unset across pure value types.
 */
bool EmptyConstruction()
{
	TOptional<int32> Number;
	TOptional<FName> Name;
	return !Number.IsSet() && !Name.IsSet();
}

bool EmptyConstructionBool()
{
	TOptional<bool> First;
	TOptional<bool> Second;
	bool bDefaultUnset = !First.IsSet() && !Second.IsSet();
	First.Set(true);
	bool bCopyIndependent = First.IsSet() && !Second.IsSet();
	TOptional<bool> StoredFalse;
	StoredFalse.Set(false);
	TOptional<bool> StillUnset;
	return bDefaultUnset && bCopyIndependent && StoredFalse.IsSet() && StoredFalse.GetValue() == false
		&& StillUnset != StoredFalse;
}

bool EmptyConstructionFName()
{
	TOptional<FName> First;
	TOptional<FName> Second;
	bool bDefaultUnset = !First.IsSet() && !Second.IsSet();
	First.Set(FName("Red"));
	return bDefaultUnset && First.IsSet() && !Second.IsSet();
}

bool EmptyConstructionFString()
{
	TOptional<FString> First;
	TOptional<FString> Second;
	bool bDefaultUnset = !First.IsSet() && !Second.IsSet();
	First.Set("alpha");
	bool bCopyIndependent = First.IsSet() && !Second.IsSet();
	TOptional<FString> EmptyText;
	EmptyText.Set("");
	return bDefaultUnset && bCopyIndependent && EmptyText.IsSet() && EmptyText.GetValue() == "";
}

bool EmptyConstructionFVector()
{
	TOptional<FVector> First;
	TOptional<FVector> Second;
	bool bDefaultUnset = !First.IsSet() && !Second.IsSet();
	First.Set(FVector(1.0f, 0.0f, 0.0f));
	return bDefaultUnset && First.IsSet() && !Second.IsSet();
}

bool Verify_EmptyConstruction()
{
	if (!EmptyConstruction()) return false;
	if (!EmptyConstructionBool()) return false;
	if (!EmptyConstructionFName()) return false;
	if (!EmptyConstructionFString()) return false;
	if (!EmptyConstructionFVector()) return false;
	return true;
}
/** @end */

/**
 * @begin CopyAssign
 * @summary Copy assignment preserves set state and value independence across pure value types.
 */
bool CopyAssign()
{
	TOptional<int32> UnsetRight;
	TOptional<int32> UnsetLeft;
	UnsetLeft = UnsetRight;
	bool bCopiedUnset = !UnsetLeft.IsSet() && !UnsetRight.IsSet();

	TOptional<int32> SetRight;
	SetRight.Set(7);
	TOptional<int32> SetLeft;
	SetLeft = SetRight;
	bool bCopiedSet = SetLeft.IsSet() && SetLeft.GetValue() == 7;
	SetRight.Set(9);
	bool bCopyIndependent = SetLeft.GetValue() == 7 && SetRight.GetValue() == 9;

	return bCopiedUnset && bCopiedSet && bCopyIndependent;
}

void FillByCopyAssign(TOptional<int32>& Result)
{
	TOptional<int32> Source;
	Source.Set(7);
	Result = Source;
}

bool ReadCopyAssign(const TOptional<int32>& Value)
{
	TOptional<int32> Copy;
	Copy = Value;
	TOptional<int32> Expected;
	Expected.Set(7);
	return Copy.IsSet() && Copy == Expected && Copy.GetValue() == 7;
}

void MutateCopyAssign(TOptional<int32>& Value)
{
	TOptional<int32> Other;
	Other.Set(11);
	Value = Other;
}

bool CopyAssignBool()
{
	TOptional<bool> UnsetRight;
	TOptional<bool> UnsetLeft;
	UnsetLeft = UnsetRight;
	bool bCopiedUnset = !UnsetLeft.IsSet() && !UnsetRight.IsSet();

	TOptional<bool> SetRight;
	SetRight.Set(false);
	TOptional<bool> SetLeft;
	SetLeft = SetRight;
	bool bCopiedSet = SetLeft.IsSet() && SetLeft.GetValue() == false;
	SetRight.Set(true);
	bool bCopyIndependent = SetLeft.GetValue() == false && SetRight.GetValue() == true;

	return bCopiedUnset && bCopiedSet && bCopyIndependent;
}

void FillByCopyAssignBool(TOptional<bool>& Result)
{
	TOptional<bool> Source;
	Source.Set(true);
	Result = Source;
}

bool ReadCopyAssignBool(const TOptional<bool>& Value)
{
	TOptional<bool> Copy;
	Copy = Value;
	TOptional<bool> Expected;
	Expected.Set(true);
	return Copy.IsSet() && Copy == Expected && Copy.GetValue() == true;
}

void MutateCopyAssignBool(TOptional<bool>& Value)
{
	TOptional<bool> Other;
	Other.Set(false);
	Value = Other;
}

bool CopyAssignFName()
{
	TOptional<FName> UnsetRight;
	TOptional<FName> UnsetLeft;
	UnsetLeft = UnsetRight;
	bool bCopiedUnset = !UnsetLeft.IsSet() && !UnsetRight.IsSet();

	TOptional<FName> SetRight;
	SetRight.Set(FName("Red"));
	TOptional<FName> SetLeft;
	SetLeft = SetRight;
	bool bCopiedSet = SetLeft.IsSet() && SetLeft.GetValue() == FName("Red");
	SetRight.Set(FName("Green"));
	bool bCopyIndependent = SetLeft.GetValue() == FName("Red") && SetRight.GetValue() == FName("Green");

	return bCopiedUnset && bCopiedSet && bCopyIndependent;
}

void FillByCopyAssignFName(TOptional<FName>& Result)
{
	TOptional<FName> Source;
	Source.Set(FName("Red"));
	Result = Source;
}

bool ReadCopyAssignFName(const TOptional<FName>& Value)
{
	TOptional<FName> Copy;
	Copy = Value;
	TOptional<FName> Expected;
	Expected.Set(FName("Red"));
	return Copy.IsSet() && Copy == Expected && Copy.GetValue() == FName("Red");
}

void MutateCopyAssignFName(TOptional<FName>& Value)
{
	TOptional<FName> Other;
	Other.Set(FName("Green"));
	Value = Other;
}

bool CopyAssignFString()
{
	TOptional<FString> UnsetRight;
	TOptional<FString> UnsetLeft;
	UnsetLeft = UnsetRight;
	bool bCopiedUnset = !UnsetLeft.IsSet() && !UnsetRight.IsSet();

	TOptional<FString> SetRight;
	SetRight.Set("alpha");
	TOptional<FString> SetLeft;
	SetLeft = SetRight;
	bool bCopiedSet = SetLeft.IsSet() && SetLeft.GetValue() == "alpha";
	SetRight.Set("beta");
	bool bCopyIndependent = SetLeft.GetValue() == "alpha" && SetRight.GetValue() == "beta";

	return bCopiedUnset && bCopiedSet && bCopyIndependent;
}

void FillByCopyAssignFString(TOptional<FString>& Result)
{
	TOptional<FString> Source;
	Source.Set("alpha");
	Result = Source;
}

bool ReadCopyAssignFString(const TOptional<FString>& Value)
{
	TOptional<FString> Copy;
	Copy = Value;
	TOptional<FString> Expected;
	Expected.Set("alpha");
	return Copy.IsSet() && Copy == Expected && Copy.GetValue() == "alpha";
}

void MutateCopyAssignFString(TOptional<FString>& Value)
{
	TOptional<FString> Other;
	Other.Set("beta");
	Value = Other;
}

bool CopyAssignFVector()
{
	TOptional<FVector> UnsetRight;
	TOptional<FVector> UnsetLeft;
	UnsetLeft = UnsetRight;
	bool bCopiedUnset = !UnsetLeft.IsSet() && !UnsetRight.IsSet();

	TOptional<FVector> SetRight;
	SetRight.Set(FVector(1.0f, 0.0f, 0.0f));
	TOptional<FVector> SetLeft;
	SetLeft = SetRight;
	bool bCopiedSet = SetLeft.IsSet() && SetLeft.GetValue().Equals(FVector(1.0f, 0.0f, 0.0f));
	SetRight.Set(FVector(0.0f, 1.0f, 0.0f));
	bool bCopyIndependent = SetLeft.GetValue().Equals(FVector(1.0f, 0.0f, 0.0f))
		&& SetRight.GetValue().Equals(FVector(0.0f, 1.0f, 0.0f));

	return bCopiedUnset && bCopiedSet && bCopyIndependent;
}

void FillByCopyAssignFVector(TOptional<FVector>& Result)
{
	TOptional<FVector> Source;
	Source.Set(FVector(1.0f, 0.0f, 0.0f));
	Result = Source;
}

bool ReadCopyAssignFVector(const TOptional<FVector>& Value)
{
	TOptional<FVector> Copy;
	Copy = Value;
	TOptional<FVector> Expected;
	Expected.Set(FVector(1.0f, 0.0f, 0.0f));
	return Copy.IsSet() && Copy == Expected && Copy.GetValue().Equals(FVector(1.0f, 0.0f, 0.0f));
}

void MutateCopyAssignFVector(TOptional<FVector>& Value)
{
	TOptional<FVector> Other;
	Other.Set(FVector(0.0f, 1.0f, 0.0f));
	Value = Other;
}

bool Verify_CopyAssign()
{
	if (!CopyAssign()) return false;
	TOptional<int32> Val_CopyAssign_Int;
	FillByCopyAssign(Val_CopyAssign_Int);
	if (!ReadCopyAssign(Val_CopyAssign_Int)) return false;
	MutateCopyAssign(Val_CopyAssign_Int);
	if (!Val_CopyAssign_Int.IsSet() || Val_CopyAssign_Int.GetValue() != 11) return false;
	if (!CopyAssignBool()) return false;
	TOptional<bool> Val_CopyAssign_Bool;
	FillByCopyAssignBool(Val_CopyAssign_Bool);
	if (!ReadCopyAssignBool(Val_CopyAssign_Bool)) return false;
	MutateCopyAssignBool(Val_CopyAssign_Bool);
	if (!Val_CopyAssign_Bool.IsSet() || Val_CopyAssign_Bool.GetValue() != false) return false;
	if (!CopyAssignFName()) return false;
	TOptional<FName> Val_CopyAssign_FName;
	FillByCopyAssignFName(Val_CopyAssign_FName);
	if (!ReadCopyAssignFName(Val_CopyAssign_FName)) return false;
	MutateCopyAssignFName(Val_CopyAssign_FName);
	if (!Val_CopyAssign_FName.IsSet() || Val_CopyAssign_FName.GetValue() != FName("Green")) return false;
	if (!CopyAssignFString()) return false;
	TOptional<FString> Val_CopyAssign_FString;
	FillByCopyAssignFString(Val_CopyAssign_FString);
	if (!ReadCopyAssignFString(Val_CopyAssign_FString)) return false;
	MutateCopyAssignFString(Val_CopyAssign_FString);
	if (!Val_CopyAssign_FString.IsSet() || Val_CopyAssign_FString.GetValue() != "beta") return false;
	if (!CopyAssignFVector()) return false;
	TOptional<FVector> Val_CopyAssign_FVector;
	FillByCopyAssignFVector(Val_CopyAssign_FVector);
	if (!ReadCopyAssignFVector(Val_CopyAssign_FVector)) return false;
	MutateCopyAssignFVector(Val_CopyAssign_FVector);
	if (!Val_CopyAssign_FVector.IsSet() || !Val_CopyAssign_FVector.GetValue().Equals(FVector(0.0f, 1.0f, 0.0f))) return false;
	return true;
}
/** @end */

/**
 * @begin ValueSemantics
 * @summary Implicit construction, unset assignment, overwrite, equality, and stored zero semantics.
 */
bool ImplicitConstructFromValue()
{
	TOptional<int32> FromValue(7);
	TOptional<FName> Named(FName("Alpha"));
	return FromValue.IsSet() && FromValue.GetValue() == 7
		&& Named.IsSet() && Named.GetValue() == FName("Alpha");
}

bool AssignUnset()
{
	TOptional<int32> Target;
	Target.Set(42);
	if (!Target.IsSet())
	{
		return false;
	}

	TOptional<int32> Unset;
	Target = Unset;
	return !Target.IsSet();
}

bool Overwrite()
{
	TOptional<int32> Optional;
	Optional.Set(1);
	if (!Optional.IsSet() || Optional.GetValue() != 1)
	{
		return false;
	}

	Optional.Set(2);
	return Optional.IsSet() && Optional.GetValue() == 2;
}

bool EqualityComparesValue()
{
	TOptional<int32> UnsetLeft;
	TOptional<int32> UnsetRight;
	TOptional<int32> Seven(7);
	TOptional<int32> SevenOther(7);
	TOptional<int32> Nine(9);
	return UnsetLeft == UnsetRight && Seven == SevenOther
		&& !(Seven == Nine) && !(UnsetLeft == Seven);
}

bool StoredZeroIsSet()
{
	TOptional<int32> Optional;
	Optional.Set(0);
	return Optional.IsSet() && Optional.GetValue() == 0;
}

bool Verify_ValueSemantics()
{
	if (!ImplicitConstructFromValue()) return false;
	if (!AssignUnset()) return false;
	if (!Overwrite()) return false;
	if (!EqualityComparesValue()) return false;
	if (!StoredZeroIsSet()) return false;
	return true;
}
/** @end */
