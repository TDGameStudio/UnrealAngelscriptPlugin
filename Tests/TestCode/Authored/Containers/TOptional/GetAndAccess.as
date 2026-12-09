/**
 * @summary Pure value TOptional Get and GetValue access tests.
 * @topic Containers, TOptional, GameHost, Positive, JIT, IsolatedEngine, GetAndAccess
 */

/**
 * @begin GetReturnsStoredValue
 * @summary Get returns stored value when set across pure value types.
 */
bool GetReturnsStoredValue()
{
	TOptional<int32> Empty;
	int32 Fallback = 9;
	const int32& FromEmpty = Empty.Get(Fallback);
	TOptional<int32> SetValue;
	SetValue.Set(7);
	int32 Ignored = 9;
	const int32& FromSet = SetValue.Get(Ignored);
	TOptional<FString> Text;
	FString TextFallback = "Beta";
	const FString& EmptyText = Text.Get(TextFallback);
	Text.Set("Alpha");
	const FString& SetText = Text.Get(TextFallback);
	return FromEmpty == 9 && Fallback == 9 && FromSet == 7
		&& EmptyText == "Beta" && SetText == "Alpha";
}

void FillByGetReturnsStoredValue(TOptional<int32>& Result)
{
	Result.Set(7);
}

bool ReadGetReturnsStoredValue(const TOptional<int32>& Value)
{
	return Value.Get(9) == 7;
}

void MutateGetReturnsStoredValue(TOptional<int32>& Value)
{
	Value.Set(11);
}

bool GetReturnsStoredValueBool()
{
	TOptional<bool> Empty;
	bool Fallback = true;
	const bool& FromEmpty = Empty.Get(Fallback);
	TOptional<bool> SetValue;
	SetValue.Set(false);
	const bool& FromSet = SetValue.Get(Fallback);
	return FromEmpty == true && Fallback == true && FromSet == false;
}

void FillByGetReturnsStoredValueBool(TOptional<bool>& Result)
{
	Result.Set(true);
}

bool ReadGetReturnsStoredValueBool(const TOptional<bool>& Value)
{
	return Value.Get(false) == true;
}

void MutateGetReturnsStoredValueBool(TOptional<bool>& Value)
{
	Value.Set(false);
}

bool GetReturnsStoredValueFName()
{
	TOptional<FName> Empty;
	FName Fallback = FName("Fallback");
	const FName& FromEmpty = Empty.Get(Fallback);
	TOptional<FName> SetValue;
	SetValue.Set(FName("Red"));
	const FName& FromSet = SetValue.Get(Fallback);
	return FromEmpty == FName("Fallback") && Fallback == FName("Fallback") && FromSet == FName("Red");
}

void FillByGetReturnsStoredValueFName(TOptional<FName>& Result)
{
	Result.Set(FName("Red"));
}

bool ReadGetReturnsStoredValueFName(const TOptional<FName>& Value)
{
	return Value.Get(FName("Fallback")) == FName("Red");
}

void MutateGetReturnsStoredValueFName(TOptional<FName>& Value)
{
	Value.Set(FName("Green"));
}

bool GetReturnsStoredValueFString()
{
	TOptional<FString> Empty;
	FString Fallback = "fallback";
	const FString& FromEmpty = Empty.Get(Fallback);
	TOptional<FString> SetValue;
	SetValue.Set("alpha");
	const FString& FromSet = SetValue.Get(Fallback);
	return FromEmpty == "fallback" && Fallback == "fallback" && FromSet == "alpha";
}

void FillByGetReturnsStoredValueFString(TOptional<FString>& Result)
{
	Result.Set("alpha");
}

bool ReadGetReturnsStoredValueFString(const TOptional<FString>& Value)
{
	return Value.Get("fallback") == "alpha";
}

void MutateGetReturnsStoredValueFString(TOptional<FString>& Value)
{
	Value.Set("beta");
}

bool GetReturnsStoredValueFVector()
{
	TOptional<FVector> Empty;
	FVector Fallback = FVector(0.0f, 1.0f, 0.0f);
	const FVector& FromEmpty = Empty.Get(Fallback);
	TOptional<FVector> SetValue;
	SetValue.Set(FVector(1.0f, 0.0f, 0.0f));
	const FVector& FromSet = SetValue.Get(Fallback);
	return FromEmpty.Equals(FVector(0.0f, 1.0f, 0.0f))
		&& Fallback.Equals(FVector(0.0f, 1.0f, 0.0f))
		&& FromSet.Equals(FVector(1.0f, 0.0f, 0.0f));
}

void FillByGetReturnsStoredValueFVector(TOptional<FVector>& Result)
{
	Result.Set(FVector(1.0f, 0.0f, 0.0f));
}

bool ReadGetReturnsStoredValueFVector(const TOptional<FVector>& Value)
{
	return Value.Get(FVector(0.0f, 1.0f, 0.0f)).Equals(FVector(1.0f, 0.0f, 0.0f));
}

void MutateGetReturnsStoredValueFVector(TOptional<FVector>& Value)
{
	Value.Set(FVector(0.0f, 1.0f, 0.0f));
}

bool Verify_GetReturnsStoredValue()
{
	if (!GetReturnsStoredValue()) return false;
	TOptional<int32> Val_GetReturnsStoredValue_Int;
	FillByGetReturnsStoredValue(Val_GetReturnsStoredValue_Int);
	if (!ReadGetReturnsStoredValue(Val_GetReturnsStoredValue_Int)) return false;
	MutateGetReturnsStoredValue(Val_GetReturnsStoredValue_Int);
	if (!Val_GetReturnsStoredValue_Int.IsSet() || Val_GetReturnsStoredValue_Int.GetValue() != 11) return false;
	if (!GetReturnsStoredValueBool()) return false;
	TOptional<bool> Val_GetReturnsStoredValue_Bool;
	FillByGetReturnsStoredValueBool(Val_GetReturnsStoredValue_Bool);
	if (!ReadGetReturnsStoredValueBool(Val_GetReturnsStoredValue_Bool)) return false;
	MutateGetReturnsStoredValueBool(Val_GetReturnsStoredValue_Bool);
	if (!Val_GetReturnsStoredValue_Bool.IsSet() || Val_GetReturnsStoredValue_Bool.GetValue() != false) return false;
	if (!GetReturnsStoredValueFName()) return false;
	TOptional<FName> Val_GetReturnsStoredValue_FName;
	FillByGetReturnsStoredValueFName(Val_GetReturnsStoredValue_FName);
	if (!ReadGetReturnsStoredValueFName(Val_GetReturnsStoredValue_FName)) return false;
	MutateGetReturnsStoredValueFName(Val_GetReturnsStoredValue_FName);
	if (!Val_GetReturnsStoredValue_FName.IsSet() || Val_GetReturnsStoredValue_FName.GetValue() != FName("Green")) return false;
	if (!GetReturnsStoredValueFString()) return false;
	TOptional<FString> Val_GetReturnsStoredValue_FString;
	FillByGetReturnsStoredValueFString(Val_GetReturnsStoredValue_FString);
	if (!ReadGetReturnsStoredValueFString(Val_GetReturnsStoredValue_FString)) return false;
	MutateGetReturnsStoredValueFString(Val_GetReturnsStoredValue_FString);
	if (!Val_GetReturnsStoredValue_FString.IsSet() || Val_GetReturnsStoredValue_FString.GetValue() != "beta") return false;
	if (!GetReturnsStoredValueFVector()) return false;
	TOptional<FVector> Val_GetReturnsStoredValue_FVector;
	FillByGetReturnsStoredValueFVector(Val_GetReturnsStoredValue_FVector);
	if (!ReadGetReturnsStoredValueFVector(Val_GetReturnsStoredValue_FVector)) return false;
	MutateGetReturnsStoredValueFVector(Val_GetReturnsStoredValue_FVector);
	if (!Val_GetReturnsStoredValue_FVector.IsSet() || !Val_GetReturnsStoredValue_FVector.GetValue().Equals(FVector(0.0f, 1.0f, 0.0f))) return false;
	return true;
}
/** @end */

/**
 * @begin GetValueReturnsStoredInt
 * @summary GetValue returns stored value when set across pure value types.
 */
bool GetValueReturnsStoredInt()
{
	TOptional<int32> Optional;
	Optional.Set(7);
	int32& Mutable = Optional.GetValue();
	bool bMutableIsSeven = Mutable == 7;
	Mutable = 11;
	const int32& ConstValue = Optional.GetValue();
	TOptional<FString> Text;
	Text.Set("Alpha");
	const FString& TextValue = Text.GetValue();
	return bMutableIsSeven && ConstValue == 11 && TextValue == "Alpha";
}

void FillByGetValueReturnsStoredInt(TOptional<int32>& Result)
{
	Result.Set(7);
}

bool ReadGetValueReturnsStoredInt(const TOptional<int32>& Value)
{
	return Value.GetValue() == 7;
}

void MutateGetValueReturnsStoredInt(TOptional<int32>& Value)
{
	Value.GetValue() = 11;
}

bool GetValueReturnsStoredIntBool()
{
	TOptional<bool> Optional;
	Optional.Set(true);
	bool& Mutable = Optional.GetValue();
	bool bMutableIsTrue = Mutable == true;
	Mutable = false;
	const bool& ConstValue = Optional.GetValue();
	return bMutableIsTrue && ConstValue == false && Optional.IsSet();
}

void FillByGetValueReturnsStoredIntBool(TOptional<bool>& Result)
{
	Result.Set(true);
}

bool ReadGetValueReturnsStoredIntBool(const TOptional<bool>& Value)
{
	return Value.GetValue() == true;
}

void MutateGetValueReturnsStoredIntBool(TOptional<bool>& Value)
{
	Value.GetValue() = false;
}

bool GetValueReturnsStoredIntFName()
{
	TOptional<FName> Optional;
	Optional.Set(FName("Red"));
	FName& Mutable = Optional.GetValue();
	bool bMutableIsRed = Mutable == FName("Red");
	Mutable = FName("Green");
	const FName& ConstValue = Optional.GetValue();
	return bMutableIsRed && ConstValue == FName("Green");
}

void FillByGetValueReturnsStoredIntFName(TOptional<FName>& Result)
{
	Result.Set(FName("Red"));
}

bool ReadGetValueReturnsStoredIntFName(const TOptional<FName>& Value)
{
	return Value.GetValue() == FName("Red");
}

void MutateGetValueReturnsStoredIntFName(TOptional<FName>& Value)
{
	Value.GetValue() = FName("Green");
}

bool GetValueReturnsStoredIntFString()
{
	TOptional<FString> Optional;
	Optional.Set("alpha");
	FString& Mutable = Optional.GetValue();
	bool bMutableIsAlpha = Mutable == "alpha";
	Mutable = "beta";
	const FString& ConstValue = Optional.GetValue();
	return bMutableIsAlpha && ConstValue == "beta";
}

void FillByGetValueReturnsStoredIntFString(TOptional<FString>& Result)
{
	Result.Set("alpha");
}

bool ReadGetValueReturnsStoredIntFString(const TOptional<FString>& Value)
{
	return Value.GetValue() == "alpha";
}

void MutateGetValueReturnsStoredIntFString(TOptional<FString>& Value)
{
	Value.GetValue() = "beta";
}

bool GetValueReturnsStoredIntFVector()
{
	TOptional<FVector> Optional;
	Optional.Set(FVector(1.0f, 0.0f, 0.0f));
	FVector& Mutable = Optional.GetValue();
	bool bMutableIsX = Mutable.Equals(FVector(1.0f, 0.0f, 0.0f));
	Mutable = FVector(0.0f, 1.0f, 0.0f);
	const FVector& ConstValue = Optional.GetValue();
	return bMutableIsX && ConstValue.Equals(FVector(0.0f, 1.0f, 0.0f));
}

void FillByGetValueReturnsStoredIntFVector(TOptional<FVector>& Result)
{
	Result.Set(FVector(1.0f, 0.0f, 0.0f));
}

bool ReadGetValueReturnsStoredIntFVector(const TOptional<FVector>& Value)
{
	return Value.GetValue().Equals(FVector(1.0f, 0.0f, 0.0f));
}

void MutateGetValueReturnsStoredIntFVector(TOptional<FVector>& Value)
{
	Value.GetValue() = FVector(0.0f, 1.0f, 0.0f);
}

bool Verify_GetValueReturnsStoredInt()
{
	if (!GetValueReturnsStoredInt()) return false;
	TOptional<int32> Val_GetValueReturnsStoredInt_Int;
	FillByGetValueReturnsStoredInt(Val_GetValueReturnsStoredInt_Int);
	if (!ReadGetValueReturnsStoredInt(Val_GetValueReturnsStoredInt_Int)) return false;
	MutateGetValueReturnsStoredInt(Val_GetValueReturnsStoredInt_Int);
	if (!Val_GetValueReturnsStoredInt_Int.IsSet() || Val_GetValueReturnsStoredInt_Int.GetValue() != 11) return false;
	if (!GetValueReturnsStoredIntBool()) return false;
	TOptional<bool> Val_GetValueReturnsStoredInt_Bool;
	FillByGetValueReturnsStoredIntBool(Val_GetValueReturnsStoredInt_Bool);
	if (!ReadGetValueReturnsStoredIntBool(Val_GetValueReturnsStoredInt_Bool)) return false;
	MutateGetValueReturnsStoredIntBool(Val_GetValueReturnsStoredInt_Bool);
	if (!Val_GetValueReturnsStoredInt_Bool.IsSet() || Val_GetValueReturnsStoredInt_Bool.GetValue() != false) return false;
	if (!GetValueReturnsStoredIntFName()) return false;
	TOptional<FName> Val_GetValueReturnsStoredInt_FName;
	FillByGetValueReturnsStoredIntFName(Val_GetValueReturnsStoredInt_FName);
	if (!ReadGetValueReturnsStoredIntFName(Val_GetValueReturnsStoredInt_FName)) return false;
	MutateGetValueReturnsStoredIntFName(Val_GetValueReturnsStoredInt_FName);
	if (!Val_GetValueReturnsStoredInt_FName.IsSet() || Val_GetValueReturnsStoredInt_FName.GetValue() != FName("Green")) return false;
	if (!GetValueReturnsStoredIntFString()) return false;
	TOptional<FString> Val_GetValueReturnsStoredInt_FString;
	FillByGetValueReturnsStoredIntFString(Val_GetValueReturnsStoredInt_FString);
	if (!ReadGetValueReturnsStoredIntFString(Val_GetValueReturnsStoredInt_FString)) return false;
	MutateGetValueReturnsStoredIntFString(Val_GetValueReturnsStoredInt_FString);
	if (!Val_GetValueReturnsStoredInt_FString.IsSet() || Val_GetValueReturnsStoredInt_FString.GetValue() != "beta") return false;
	if (!GetValueReturnsStoredIntFVector()) return false;
	TOptional<FVector> Val_GetValueReturnsStoredInt_FVector;
	FillByGetValueReturnsStoredIntFVector(Val_GetValueReturnsStoredInt_FVector);
	if (!ReadGetValueReturnsStoredIntFVector(Val_GetValueReturnsStoredInt_FVector)) return false;
	MutateGetValueReturnsStoredIntFVector(Val_GetValueReturnsStoredInt_FVector);
	if (!Val_GetValueReturnsStoredInt_FVector.IsSet() || !Val_GetValueReturnsStoredInt_FVector.GetValue().Equals(FVector(0.0f, 1.0f, 0.0f))) return false;
	return true;
}
/** @end */

/**
 * @begin GetUnsetReturnsDefault
 * @summary Get returns fallback default when optional is unset.
 */
bool GetUnsetReturnsDefault()
{
	TOptional<int32> Optional;
	return Optional.Get(7) == 7 && !Optional.IsSet();
}

bool Verify_GetUnsetReturnsDefault()
{
	if (!GetUnsetReturnsDefault()) return false;
	return true;
}
/** @end */
