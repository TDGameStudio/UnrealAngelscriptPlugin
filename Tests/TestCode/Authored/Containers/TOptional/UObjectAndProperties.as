/**
 * @summary TOptional<UObject> and UPROPERTY lifecycle tests.
 * @topic Containers, TOptional, GameHost, Positive, UObject, IsolatedEngine
 */

/**
 * @begin UObjectConstructionAndAssign
 * @summary TOptional<UObject> empty construction and copy assignment.
 */
UCLASS()
class UTOptionalEmptyConstructionUObjectHost : UObject
{
}

bool EmptyConstructionUObject()
{
	TOptional<UObject> First;
	TOptional<UObject> Second;
	bool bDefaultUnset = !First.IsSet() && !Second.IsSet();
	UObject Object = NewObject(GetTransientPackage(), UTOptionalEmptyConstructionUObjectHost::StaticClass(), FName("EmptyConstruction_First"), true);
	if (Object == nullptr)
	{
		return false;
	}

	First.Set(Object);
	bool bCopyIndependent = First.IsSet() && !Second.IsSet();
	TOptional<UObject> NullHeld;
	NullHeld.Set(nullptr);
	return bDefaultUnset && bCopyIndependent && NullHeld.IsSet() && NullHeld.GetValue() == nullptr;
}

UCLASS()
class UTOptionalCopyAssignUObjectHost : UObject
{
}

bool CopyAssignUObject()
{
	TOptional<UObject> UnsetRight;
	TOptional<UObject> UnsetLeft;
	UnsetLeft = UnsetRight;
	bool bCopiedUnset = !UnsetLeft.IsSet() && !UnsetRight.IsSet();

	UObject First = NewObject(GetTransientPackage(), UTOptionalCopyAssignUObjectHost::StaticClass(), FName("CopyAssign_First"), true);
	UObject Second = NewObject(GetTransientPackage(), UTOptionalCopyAssignUObjectHost::StaticClass(), FName("CopyAssign_Second"), true);
	if (First == nullptr || Second == nullptr || First == Second)
	{
		return false;
	}

	TOptional<UObject> SetRight;
	SetRight.Set(First);
	TOptional<UObject> SetLeft;
	SetLeft = SetRight;
	bool bCopiedSet = SetLeft.IsSet() && SetLeft.GetValue() == First;
	SetRight.Set(Second);
	bool bCopyIndependent = SetLeft.GetValue() == First && SetRight.GetValue() == Second;

	return bCopiedUnset && bCopiedSet && bCopyIndependent;
}

UCLASS()
class UTOptionalFillByCopyAssignUObjectHost : UObject
{
}

void FillByCopyAssignUObject(TOptional<UObject>& Result)
{
	TOptional<UObject> Source;
	Source.Set(NewObject(GetTransientPackage(), UTOptionalFillByCopyAssignUObjectHost::StaticClass(), FName("FillByCopyAssign_0"), true));
	Result = Source;
}

bool ReadCopyAssignUObject(const TOptional<UObject>& Value)
{
	TOptional<UObject> Copy;
	Copy = Value;
	return Copy.IsSet() && Copy == Value && Copy.GetValue() != nullptr;
}

UCLASS()
class UTOptionalMutateCopyAssignUObjectHost : UObject
{
}

void MutateCopyAssignUObject(TOptional<UObject>& Value)
{
	TOptional<UObject> Other;
	Other.Set(NewObject(GetTransientPackage(), UTOptionalMutateCopyAssignUObjectHost::StaticClass(), FName("MutateCopyAssign_Replace"), true));
	Value = Other;
}

bool Verify_UObjectConstructionAndAssign()
{
	if (!EmptyConstructionUObject()) return false;
	if (!CopyAssignUObject()) return false;
	TOptional<UObject> Val_CopyAssign_UObject;
	FillByCopyAssignUObject(Val_CopyAssign_UObject);
	if (!ReadCopyAssignUObject(Val_CopyAssign_UObject)) return false;
	MutateCopyAssignUObject(Val_CopyAssign_UObject);
	if (!Val_CopyAssign_UObject.IsSet() || Val_CopyAssign_UObject.GetValue() == nullptr) return false;
	return true;
}
/** @end */

/**
 * @begin UObjectSetAndReset
 * @summary TOptional<UObject> Set, Reset, and IsSet across parameter directions.
 */
UCLASS()
class UTOptionalSetValueUObjectHost : UObject
{
}

bool SetValueUObject()
{
	TOptional<UObject> Optional;
	UObject First = NewObject(GetTransientPackage(), UTOptionalSetValueUObjectHost::StaticClass(), FName("SetValue_First"), true);
	if (First == nullptr)
	{
		return false;
	}

	Optional.Set(First);
	return Optional.IsSet() && Optional.GetValue() == First;
}

UCLASS()
class UTOptionalFillBySetValueUObjectHost : UObject
{
}

void FillBySetValueUObject(TOptional<UObject>& Result)
{
	Result.Set(NewObject(GetTransientPackage(), UTOptionalFillBySetValueUObjectHost::StaticClass(), FName("FillBySetValue_0"), true));
}

bool ReadSetValueUObject(const TOptional<UObject>& Value)
{
	return Value.IsSet() && Value.GetValue() != nullptr;
}

UCLASS()
class UTOptionalMutateSetValueUObjectHost : UObject
{
}

void MutateSetValueUObject(TOptional<UObject>& Value)
{
	Value.Set(NewObject(GetTransientPackage(), UTOptionalMutateSetValueUObjectHost::StaticClass(), FName("MutateSetValue_Replace"), true));
}

bool Verify_UObjectSetValue()
{
	if (!SetValueUObject()) return false;
	TOptional<UObject> Val_SetValue_UObject;
	FillBySetValueUObject(Val_SetValue_UObject);
	if (!ReadSetValueUObject(Val_SetValue_UObject)) return false;
	MutateSetValueUObject(Val_SetValue_UObject);
	if (!Val_SetValue_UObject.IsSet() || Val_SetValue_UObject.GetValue() == nullptr) return false;
	return true;
}

UCLASS()
class UTOptionalResetClearsUObjectHost : UObject
{
}

bool ResetClearsUObject()
{
	TOptional<UObject> Optional;
	Optional.Set(nullptr);
	bool bNullWasSet = Optional.IsSet();
	Optional.Reset();
	bool bNullReset = !Optional.IsSet();
	UObject First = NewObject(GetTransientPackage(), UTOptionalResetClearsUObjectHost::StaticClass(), FName("ResetClears_First"), true);
	if (First == nullptr)
	{
		return false;
	}

	Optional.Set(First);
	Optional.Reset();
	return bNullWasSet && bNullReset && !Optional.IsSet() && Optional.Get(nullptr) == nullptr;
}

UCLASS()
class UTOptionalFillByResetClearsUObjectHost : UObject
{
}

void FillByResetClearsUObject(TOptional<UObject>& Result)
{
	Result.Set(NewObject(GetTransientPackage(), UTOptionalFillByResetClearsUObjectHost::StaticClass(), FName("FillByResetClears_0"), true));
	Result.Reset();
}

bool ReadResetClearsUObject(const TOptional<UObject>& Value)
{
	return Value.IsSet() && Value.GetValue() != nullptr;
}

void MutateResetClearsUObject(TOptional<UObject>& Value)
{
	Value.Reset();
}

bool Verify_UObjectResetClears()
{
	if (!ResetClearsUObject()) return false;
	TOptional<UObject> Val_ResetClears_UObject;
	FillByResetClearsUObject(Val_ResetClears_UObject);
	if (Val_ResetClears_UObject.IsSet()) return false;
	Val_ResetClears_UObject.Set(NewObject(GetTransientPackage(), UTOptionalFillByResetClearsUObjectHost::StaticClass(), FName("OptVerify_ResetClears"), true));
	if (!ReadResetClearsUObject(Val_ResetClears_UObject)) return false;
	MutateResetClearsUObject(Val_ResetClears_UObject);
	if (Val_ResetClears_UObject.IsSet()) return false;
	return true;
}

UCLASS()
class UTOptionalIsSetAfterSetUObjectHost : UObject
{
}

bool IsSetAfterSetUObject()
{
	TOptional<UObject> Empty;
	TOptional<UObject> NullHeld;
	NullHeld.Set(nullptr);
	TOptional<UObject> SetValue;
	UObject First = NewObject(GetTransientPackage(), UTOptionalIsSetAfterSetUObjectHost::StaticClass(), FName("IsSetAfterSet_First"), true);
	if (First == nullptr)
	{
		return false;
	}

	SetValue.Set(First);
	return !Empty.IsSet() && NullHeld.IsSet() && SetValue.IsSet();
}

UCLASS()
class UTOptionalFillByIsSetAfterSetUObjectHost : UObject
{
}

void FillByIsSetAfterSetUObject(TOptional<UObject>& Result)
{
	Result.Set(NewObject(GetTransientPackage(), UTOptionalFillByIsSetAfterSetUObjectHost::StaticClass(), FName("FillByIsSetAfterSet_0"), true));
}

bool ReadIsSetAfterSetUObject(const TOptional<UObject>& Value)
{
	return Value.IsSet();
}

void MutateIsSetAfterSetUObject(TOptional<UObject>& Value)
{
	Value.Reset();
}

bool Verify_UObjectIsSetAfterSet()
{
	if (!IsSetAfterSetUObject()) return false;
	TOptional<UObject> Val_IsSetAfterSet_UObject;
	FillByIsSetAfterSetUObject(Val_IsSetAfterSet_UObject);
	if (!ReadIsSetAfterSetUObject(Val_IsSetAfterSet_UObject)) return false;
	MutateIsSetAfterSetUObject(Val_IsSetAfterSet_UObject);
	if (Val_IsSetAfterSet_UObject.IsSet()) return false;
	return true;
}

bool Verify_UObjectSetAndReset()
{
	if (!Verify_UObjectSetValue()) return false;
	if (!Verify_UObjectResetClears()) return false;
	if (!Verify_UObjectIsSetAfterSet()) return false;
	return true;
}
/** @end */

/**
 * @begin UObjectGetAndAccess
 * @summary TOptional<UObject> Get and GetValue across parameter directions.
 */
UCLASS()
class UTOptionalGetReturnsStoredValueUObjectHost : UObject
{
}

bool GetReturnsStoredValueUObject()
{
	UObject First = NewObject(GetTransientPackage(), UTOptionalGetReturnsStoredValueUObjectHost::StaticClass(), FName("GetReturnsStoredValue_First"), true);
	UObject Fallback = NewObject(GetTransientPackage(), UTOptionalGetReturnsStoredValueUObjectHost::StaticClass(), FName("GetReturnsStoredValue_Fallback"), true);
	if (First == nullptr || Fallback == nullptr || First == Fallback)
	{
		return false;
	}

	TOptional<UObject> Empty;
	const UObject& FromEmpty = Empty.Get(Fallback);
	TOptional<UObject> SetValue;
	SetValue.Set(First);
	const UObject& FromSet = SetValue.Get(Fallback);
	return FromEmpty == Fallback && FromSet == First;
}

UCLASS()
class UTOptionalFillByGetReturnsStoredValueUObjectHost : UObject
{
}

void FillByGetReturnsStoredValueUObject(TOptional<UObject>& Result)
{
	Result.Set(NewObject(GetTransientPackage(), UTOptionalFillByGetReturnsStoredValueUObjectHost::StaticClass(), FName("FillByGetReturnsStoredValue_0"), true));
}

bool ReadGetReturnsStoredValueUObject(const TOptional<UObject>& Value)
{
	return Value.Get(nullptr) != nullptr;
}

UCLASS()
class UTOptionalMutateGetReturnsStoredValueUObjectHost : UObject
{
}

void MutateGetReturnsStoredValueUObject(TOptional<UObject>& Value)
{
	Value.Set(NewObject(GetTransientPackage(), UTOptionalMutateGetReturnsStoredValueUObjectHost::StaticClass(), FName("MutateGetReturnsStoredValue_Replace"), true));
}

bool Verify_UObjectGetReturnsStoredValue()
{
	if (!GetReturnsStoredValueUObject()) return false;
	TOptional<UObject> Val_GetReturnsStoredValue_UObject;
	FillByGetReturnsStoredValueUObject(Val_GetReturnsStoredValue_UObject);
	if (!ReadGetReturnsStoredValueUObject(Val_GetReturnsStoredValue_UObject)) return false;
	MutateGetReturnsStoredValueUObject(Val_GetReturnsStoredValue_UObject);
	if (!Val_GetReturnsStoredValue_UObject.IsSet() || Val_GetReturnsStoredValue_UObject.GetValue() == nullptr) return false;
	return true;
}

UCLASS()
class UTOptionalGetValueReturnsStoredIntUObjectHost : UObject
{
}

bool GetValueReturnsStoredIntUObject()
{
	UObject First = NewObject(GetTransientPackage(), UTOptionalGetValueReturnsStoredIntUObjectHost::StaticClass(), FName("GetValueReturnsStoredInt_First"), true);
	UObject Second = NewObject(GetTransientPackage(), UTOptionalGetValueReturnsStoredIntUObjectHost::StaticClass(), FName("GetValueReturnsStoredInt_Second"), true);
	if (First == nullptr || Second == nullptr || First == Second)
	{
		return false;
	}

	TOptional<UObject> Optional;
	Optional.Set(First);
	UObject& Mutable = Optional.GetValue();
	bool bMutableIsFirst = Mutable == First;
	Mutable = Second;
	const UObject& ConstValue = Optional.GetValue();
	return bMutableIsFirst && ConstValue == Second && Optional.IsSet();
}

UCLASS()
class UTOptionalFillByGetValueReturnsStoredIntUObjectHost : UObject
{
}

void FillByGetValueReturnsStoredIntUObject(TOptional<UObject>& Result)
{
	Result.Set(NewObject(GetTransientPackage(), UTOptionalFillByGetValueReturnsStoredIntUObjectHost::StaticClass(), FName("FillByGetValueReturnsStoredInt_0"), true));
}

bool ReadGetValueReturnsStoredIntUObject(const TOptional<UObject>& Value)
{
	return Value.GetValue() != nullptr;
}

UCLASS()
class UTOptionalMutateGetValueReturnsStoredIntUObjectHost : UObject
{
}

void MutateGetValueReturnsStoredIntUObject(TOptional<UObject>& Value)
{
	Value.GetValue() = NewObject(GetTransientPackage(), UTOptionalMutateGetValueReturnsStoredIntUObjectHost::StaticClass(), FName("MutateGetValueReturnsStoredInt_Replace"), true);
}

bool Verify_UObjectGetValueReturnsStoredInt()
{
	if (!GetValueReturnsStoredIntUObject()) return false;
	TOptional<UObject> Val_GetValueReturnsStoredInt_UObject;
	FillByGetValueReturnsStoredIntUObject(Val_GetValueReturnsStoredInt_UObject);
	if (!ReadGetValueReturnsStoredIntUObject(Val_GetValueReturnsStoredInt_UObject)) return false;
	MutateGetValueReturnsStoredIntUObject(Val_GetValueReturnsStoredInt_UObject);
	if (!Val_GetValueReturnsStoredInt_UObject.IsSet() || Val_GetValueReturnsStoredInt_UObject.GetValue() == nullptr) return false;
	return true;
}

bool Verify_UObjectGetAndAccess()
{
	if (!Verify_UObjectGetReturnsStoredValue()) return false;
	if (!Verify_UObjectGetValueReturnsStoredInt()) return false;
	return true;
}
/** @end */

/**
 * @begin Properties
 * @summary TOptional UPROPERTY default unset state, per-instance isolation, and Set/Reset.
 */
UCLASS()
class UTOptionalPropertyHolder : UObject
{
	UPROPERTY()
	TOptional<int32> Value;
}

bool ObjectProperty()
{
	UTOptionalPropertyHolder Holder = Cast<UTOptionalPropertyHolder>(
		NewObject(GetTransientPackage(), UTOptionalPropertyHolder::StaticClass(), FName("TOptionalProperty_Host"), true));
	if (Holder == nullptr)
	{
		return false;
	}

	return !Holder.Value.IsSet();
}

UCLASS()
class UTOptionalPropertyPerInstanceHolder : UObject
{
	UPROPERTY()
	TOptional<int32> Value;
}

bool PropertyPerInstance()
{
	UTOptionalPropertyPerInstanceHolder First = Cast<UTOptionalPropertyPerInstanceHolder>(
		NewObject(GetTransientPackage(), UTOptionalPropertyPerInstanceHolder::StaticClass(), FName("TOptionalProperty_First"), true));
	UTOptionalPropertyPerInstanceHolder Second = Cast<UTOptionalPropertyPerInstanceHolder>(
		NewObject(GetTransientPackage(), UTOptionalPropertyPerInstanceHolder::StaticClass(), FName("TOptionalProperty_Second"), true));
	if (First == nullptr || Second == nullptr || First == Second)
	{
		return false;
	}

	First.Value.Set(42);
	return First.Value.IsSet()
		&& First.Value.GetValue() == 42
		&& !Second.Value.IsSet();
}

UCLASS()
class UTOptionalPropertySetAndResetHolder : UObject
{
	UPROPERTY()
	TOptional<int32> Value;
}

bool PropertySetAndReset()
{
	UTOptionalPropertySetAndResetHolder Holder = Cast<UTOptionalPropertySetAndResetHolder>(
		NewObject(GetTransientPackage(), UTOptionalPropertySetAndResetHolder::StaticClass(), FName("TOptionalProperty_SetReset"), true));
	if (Holder == nullptr)
	{
		return false;
	}

	Holder.Value.Set(42);
	if (!Holder.Value.IsSet() || Holder.Value.GetValue() != 42)
	{
		return false;
	}

	Holder.Value.Reset();
	return !Holder.Value.IsSet() && Holder.Value.Get(7) == 7;
}

bool Verify_Properties()
{
	if (!ObjectProperty()) return false;
	if (!PropertyPerInstance()) return false;
	if (!PropertySetAndReset()) return false;
	return true;
}
/** @end */

/**
 * @begin NestedContainers
 * @summary Promoted nested-container TOptional declarations (TArray, TMap, and nested TOptional).
 */
UCLASS()
class UTOptionalOfArrayPropertyHost : UObject
{
	UPROPERTY()
	TOptional<TArray<int32>> Optional;
}

bool Verify_NestedContainers()
{
	TOptional<TArray<int32>> ArrayOpt;
	TOptional<TMap<int32, int32>> MapOpt;
	TOptional<TOptional<int32>> NestedOpt;
	return !ArrayOpt.IsSet() && !MapOpt.IsSet() && !NestedOpt.IsSet();
}
/** @end */
