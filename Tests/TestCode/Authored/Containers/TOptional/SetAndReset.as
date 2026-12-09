/**
 * @summary Pure value TOptional Set, Reset, and IsSet tests.
 * @topic Containers, TOptional, GameHost, Positive, JIT, IsolatedEngine, SetAndReset
 */

/**
 * @begin SetValue
 * @summary Set stores values across pure value types and parameter directions.
 */
bool SetValue()
{
	TOptional<int32> Optional;
	Optional.Set(7);
	TOptional<FName> Named;
	Named.Set(FName("Alpha"));
	return Optional.IsSet() && Optional.GetValue() == 7
		&& Named.IsSet() && Named.GetValue() == FName("Alpha");
}

void FillBySetValue(TOptional<int32>& Result)
{
	Result.Set(7);
}

bool ReadSetValue(const TOptional<int32>& Value)
{
	return Value.IsSet() && Value.GetValue() == 7;
}

void MutateSetValue(TOptional<int32>& Value)
{
	Value.Set(11);
}

bool SetValueBool()
{
	TOptional<bool> Optional;
	Optional.Set(false);
	return Optional.IsSet() && Optional.GetValue() == false;
}

void FillBySetValueBool(TOptional<bool>& Result)
{
	Result.Set(true);
}

bool ReadSetValueBool(const TOptional<bool>& Value)
{
	return Value.IsSet() && Value.GetValue() == true;
}

void MutateSetValueBool(TOptional<bool>& Value)
{
	Value.Set(false);
}

bool SetValueFName()
{
	TOptional<FName> Optional;
	Optional.Set(FName("Red"));
	return Optional.IsSet() && Optional.GetValue() == FName("Red");
}

void FillBySetValueFName(TOptional<FName>& Result)
{
	Result.Set(FName("Red"));
}

bool ReadSetValueFName(const TOptional<FName>& Value)
{
	return Value.IsSet() && Value.GetValue() == FName("Red");
}

void MutateSetValueFName(TOptional<FName>& Value)
{
	Value.Set(FName("Green"));
}

bool SetValueFString()
{
	TOptional<FString> Optional;
	Optional.Set("alpha");
	return Optional.IsSet() && Optional.GetValue() == "alpha";
}

void FillBySetValueFString(TOptional<FString>& Result)
{
	Result.Set("alpha");
}

bool ReadSetValueFString(const TOptional<FString>& Value)
{
	return Value.IsSet() && Value.GetValue() == "alpha";
}

void MutateSetValueFString(TOptional<FString>& Value)
{
	Value.Set("beta");
}

bool SetValueFVector()
{
	TOptional<FVector> Optional;
	Optional.Set(FVector(1.0f, 0.0f, 0.0f));
	return Optional.IsSet() && Optional.GetValue().Equals(FVector(1.0f, 0.0f, 0.0f));
}

void FillBySetValueFVector(TOptional<FVector>& Result)
{
	Result.Set(FVector(1.0f, 0.0f, 0.0f));
}

bool ReadSetValueFVector(const TOptional<FVector>& Value)
{
	return Value.IsSet() && Value.GetValue().Equals(FVector(1.0f, 0.0f, 0.0f));
}

void MutateSetValueFVector(TOptional<FVector>& Value)
{
	Value.Set(FVector(0.0f, 1.0f, 0.0f));
}

bool Verify_SetValue()
{
	if (!SetValue()) return false;
	TOptional<int32> Val_SetValue_Int;
	FillBySetValue(Val_SetValue_Int);
	if (!ReadSetValue(Val_SetValue_Int)) return false;
	MutateSetValue(Val_SetValue_Int);
	if (!Val_SetValue_Int.IsSet() || Val_SetValue_Int.GetValue() != 11) return false;
	if (!SetValueBool()) return false;
	TOptional<bool> Val_SetValue_Bool;
	FillBySetValueBool(Val_SetValue_Bool);
	if (!ReadSetValueBool(Val_SetValue_Bool)) return false;
	MutateSetValueBool(Val_SetValue_Bool);
	if (!Val_SetValue_Bool.IsSet() || Val_SetValue_Bool.GetValue() != false) return false;
	if (!SetValueFName()) return false;
	TOptional<FName> Val_SetValue_FName;
	FillBySetValueFName(Val_SetValue_FName);
	if (!ReadSetValueFName(Val_SetValue_FName)) return false;
	MutateSetValueFName(Val_SetValue_FName);
	if (!Val_SetValue_FName.IsSet() || Val_SetValue_FName.GetValue() != FName("Green")) return false;
	if (!SetValueFString()) return false;
	TOptional<FString> Val_SetValue_FString;
	FillBySetValueFString(Val_SetValue_FString);
	if (!ReadSetValueFString(Val_SetValue_FString)) return false;
	MutateSetValueFString(Val_SetValue_FString);
	if (!Val_SetValue_FString.IsSet() || Val_SetValue_FString.GetValue() != "beta") return false;
	if (!SetValueFVector()) return false;
	TOptional<FVector> Val_SetValue_FVector;
	FillBySetValueFVector(Val_SetValue_FVector);
	if (!ReadSetValueFVector(Val_SetValue_FVector)) return false;
	MutateSetValueFVector(Val_SetValue_FVector);
	if (!Val_SetValue_FVector.IsSet() || !Val_SetValue_FVector.GetValue().Equals(FVector(0.0f, 1.0f, 0.0f))) return false;
	return true;
}
/** @end */

/**
 * @begin ResetClears
 * @summary Reset clears set optionals across pure value types and parameter directions.
 */
bool ResetClears()
{
	TOptional<int32> Optional;
	Optional.Set(7);
	Optional.Reset();
	bool bResetUnset = !Optional.IsSet();
	Optional.Reset();
	return bResetUnset && !Optional.IsSet();
}

void FillByResetClears(TOptional<int32>& Result)
{
	Result.Set(7);
	Result.Reset();
}

bool ReadResetClears(const TOptional<int32>& Value)
{
	return Value.IsSet() && Value.GetValue() == 7;
}

void MutateResetClears(TOptional<int32>& Value)
{
	Value.Reset();
}

bool ResetClearsBool()
{
	TOptional<bool> Optional;
	Optional.Set(false);
	bool bWasSet = Optional.IsSet();
	Optional.Reset();
	return bWasSet && !Optional.IsSet() && Optional.Get(true) == true;
}

void FillByResetClearsBool(TOptional<bool>& Result)
{
	Result.Set(true);
	Result.Reset();
}

bool ReadResetClearsBool(const TOptional<bool>& Value)
{
	return Value.IsSet() && Value.GetValue() == true;
}

void MutateResetClearsBool(TOptional<bool>& Value)
{
	Value.Reset();
}

bool ResetClearsFName()
{
	TOptional<FName> Optional;
	Optional.Set(FName("Red"));
	Optional.Reset();
	bool bResetUnset = !Optional.IsSet();
	Optional.Reset();
	return bResetUnset && !Optional.IsSet();
}

void FillByResetClearsFName(TOptional<FName>& Result)
{
	Result.Set(FName("Red"));
	Result.Reset();
}

bool ReadResetClearsFName(const TOptional<FName>& Value)
{
	return Value.IsSet() && Value.GetValue() == FName("Red");
}

void MutateResetClearsFName(TOptional<FName>& Value)
{
	Value.Reset();
}

bool ResetClearsFString()
{
	TOptional<FString> Optional;
	Optional.Set("alpha");
	Optional.Reset();
	bool bResetUnset = !Optional.IsSet();
	Optional.Reset();
	return bResetUnset && !Optional.IsSet();
}

void FillByResetClearsFString(TOptional<FString>& Result)
{
	Result.Set("alpha");
	Result.Reset();
}

bool ReadResetClearsFString(const TOptional<FString>& Value)
{
	return Value.IsSet() && Value.GetValue() == "alpha";
}

void MutateResetClearsFString(TOptional<FString>& Value)
{
	Value.Reset();
}

bool ResetClearsFVector()
{
	TOptional<FVector> Optional;
	Optional.Set(FVector(1.0f, 0.0f, 0.0f));
	Optional.Reset();
	bool bResetUnset = !Optional.IsSet();
	Optional.Reset();
	return bResetUnset && !Optional.IsSet();
}

void FillByResetClearsFVector(TOptional<FVector>& Result)
{
	Result.Set(FVector(1.0f, 0.0f, 0.0f));
	Result.Reset();
}

bool ReadResetClearsFVector(const TOptional<FVector>& Value)
{
	return Value.IsSet() && Value.GetValue().Equals(FVector(1.0f, 0.0f, 0.0f));
}

void MutateResetClearsFVector(TOptional<FVector>& Value)
{
	Value.Reset();
}

bool Verify_ResetClears()
{
	if (!ResetClears()) return false;
	TOptional<int32> Val_ResetClears_Int;
	FillByResetClears(Val_ResetClears_Int);
	if (Val_ResetClears_Int.IsSet()) return false;
	Val_ResetClears_Int.Set(7);
	if (!ReadResetClears(Val_ResetClears_Int)) return false;
	MutateResetClears(Val_ResetClears_Int);
	if (Val_ResetClears_Int.IsSet()) return false;
	if (!ResetClearsBool()) return false;
	TOptional<bool> Val_ResetClears_Bool;
	FillByResetClearsBool(Val_ResetClears_Bool);
	if (Val_ResetClears_Bool.IsSet()) return false;
	Val_ResetClears_Bool.Set(true);
	if (!ReadResetClearsBool(Val_ResetClears_Bool)) return false;
	MutateResetClearsBool(Val_ResetClears_Bool);
	if (Val_ResetClears_Bool.IsSet()) return false;
	if (!ResetClearsFName()) return false;
	TOptional<FName> Val_ResetClears_FName;
	FillByResetClearsFName(Val_ResetClears_FName);
	if (Val_ResetClears_FName.IsSet()) return false;
	Val_ResetClears_FName.Set(FName("Red"));
	if (!ReadResetClearsFName(Val_ResetClears_FName)) return false;
	MutateResetClearsFName(Val_ResetClears_FName);
	if (Val_ResetClears_FName.IsSet()) return false;
	if (!ResetClearsFString()) return false;
	TOptional<FString> Val_ResetClears_FString;
	FillByResetClearsFString(Val_ResetClears_FString);
	if (Val_ResetClears_FString.IsSet()) return false;
	Val_ResetClears_FString.Set("alpha");
	if (!ReadResetClearsFString(Val_ResetClears_FString)) return false;
	MutateResetClearsFString(Val_ResetClears_FString);
	if (Val_ResetClears_FString.IsSet()) return false;
	if (!ResetClearsFVector()) return false;
	TOptional<FVector> Val_ResetClears_FVector;
	FillByResetClearsFVector(Val_ResetClears_FVector);
	if (Val_ResetClears_FVector.IsSet()) return false;
	Val_ResetClears_FVector.Set(FVector(1.0f, 0.0f, 0.0f));
	if (!ReadResetClearsFVector(Val_ResetClears_FVector)) return false;
	MutateResetClearsFVector(Val_ResetClears_FVector);
	if (Val_ResetClears_FVector.IsSet()) return false;
	return true;
}
/** @end */

/**
 * @begin IsSetAfterSet
 * @summary IsSet reports true after Set across pure value types and parameter directions.
 */
bool IsSetAfterSet()
{
	TOptional<int32> Empty;
	TOptional<int32> SetValue;
	SetValue.Set(7);
	return !Empty.IsSet() && SetValue.IsSet();
}

void FillByIsSetAfterSet(TOptional<int32>& Result)
{
	Result.Set(7);
}

bool ReadIsSetAfterSet(const TOptional<int32>& Value)
{
	return Value.IsSet();
}

void MutateIsSetAfterSet(TOptional<int32>& Value)
{
	Value.Reset();
}

bool IsSetAfterSetBool()
{
	TOptional<bool> Empty;
	TOptional<bool> SetValue;
	SetValue.Set(false);
	return !Empty.IsSet() && SetValue.IsSet();
}

void FillByIsSetAfterSetBool(TOptional<bool>& Result)
{
	Result.Set(true);
}

bool ReadIsSetAfterSetBool(const TOptional<bool>& Value)
{
	return Value.IsSet();
}

void MutateIsSetAfterSetBool(TOptional<bool>& Value)
{
	Value.Reset();
}

bool IsSetAfterSetFName()
{
	TOptional<FName> Empty;
	TOptional<FName> SetValue;
	SetValue.Set(FName("Red"));
	return !Empty.IsSet() && SetValue.IsSet();
}

void FillByIsSetAfterSetFName(TOptional<FName>& Result)
{
	Result.Set(FName("Red"));
}

bool ReadIsSetAfterSetFName(const TOptional<FName>& Value)
{
	return Value.IsSet();
}

void MutateIsSetAfterSetFName(TOptional<FName>& Value)
{
	Value.Reset();
}

bool IsSetAfterSetFString()
{
	TOptional<FString> Empty;
	TOptional<FString> SetValue;
	SetValue.Set("alpha");
	TOptional<FString> EmptyText;
	EmptyText.Set("");
	return !Empty.IsSet() && SetValue.IsSet() && EmptyText.IsSet();
}

void FillByIsSetAfterSetFString(TOptional<FString>& Result)
{
	Result.Set("alpha");
}

bool ReadIsSetAfterSetFString(const TOptional<FString>& Value)
{
	return Value.IsSet();
}

void MutateIsSetAfterSetFString(TOptional<FString>& Value)
{
	Value.Reset();
}

bool IsSetAfterSetFVector()
{
	TOptional<FVector> Empty;
	TOptional<FVector> SetValue;
	SetValue.Set(FVector(0.0f, 0.0f, 0.0f));
	return !Empty.IsSet() && SetValue.IsSet();
}

void FillByIsSetAfterSetFVector(TOptional<FVector>& Result)
{
	Result.Set(FVector(1.0f, 0.0f, 0.0f));
}

bool ReadIsSetAfterSetFVector(const TOptional<FVector>& Value)
{
	return Value.IsSet();
}

void MutateIsSetAfterSetFVector(TOptional<FVector>& Value)
{
	Value.Reset();
}

bool Verify_IsSetAfterSet()
{
	if (!IsSetAfterSet()) return false;
	TOptional<int32> Val_IsSetAfterSet_Int;
	FillByIsSetAfterSet(Val_IsSetAfterSet_Int);
	if (!ReadIsSetAfterSet(Val_IsSetAfterSet_Int)) return false;
	MutateIsSetAfterSet(Val_IsSetAfterSet_Int);
	if (Val_IsSetAfterSet_Int.IsSet()) return false;
	if (!IsSetAfterSetBool()) return false;
	TOptional<bool> Val_IsSetAfterSet_Bool;
	FillByIsSetAfterSetBool(Val_IsSetAfterSet_Bool);
	if (!ReadIsSetAfterSetBool(Val_IsSetAfterSet_Bool)) return false;
	MutateIsSetAfterSetBool(Val_IsSetAfterSet_Bool);
	if (Val_IsSetAfterSet_Bool.IsSet()) return false;
	if (!IsSetAfterSetFName()) return false;
	TOptional<FName> Val_IsSetAfterSet_FName;
	FillByIsSetAfterSetFName(Val_IsSetAfterSet_FName);
	if (!ReadIsSetAfterSetFName(Val_IsSetAfterSet_FName)) return false;
	MutateIsSetAfterSetFName(Val_IsSetAfterSet_FName);
	if (Val_IsSetAfterSet_FName.IsSet()) return false;
	if (!IsSetAfterSetFString()) return false;
	TOptional<FString> Val_IsSetAfterSet_FString;
	FillByIsSetAfterSetFString(Val_IsSetAfterSet_FString);
	if (!ReadIsSetAfterSetFString(Val_IsSetAfterSet_FString)) return false;
	MutateIsSetAfterSetFString(Val_IsSetAfterSet_FString);
	if (Val_IsSetAfterSet_FString.IsSet()) return false;
	if (!IsSetAfterSetFVector()) return false;
	TOptional<FVector> Val_IsSetAfterSet_FVector;
	FillByIsSetAfterSetFVector(Val_IsSetAfterSet_FVector);
	if (!ReadIsSetAfterSetFVector(Val_IsSetAfterSet_FVector)) return false;
	MutateIsSetAfterSetFVector(Val_IsSetAfterSet_FVector);
	if (Val_IsSetAfterSet_FVector.IsSet()) return false;
	return true;
}
/** @end */
