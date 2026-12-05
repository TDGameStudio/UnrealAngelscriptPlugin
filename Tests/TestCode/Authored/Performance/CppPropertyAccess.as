/**
 * @version v1
 * @summary Performance benchmark: Bound C++ property get/set across scalars, strings, math, and containers.
 * @topic Performance
 *
 * CppPropertyAccess // Performance benchmark: Bound C++ property get/set across scalars, strings, math, and containers.
 */
/**
 * @begin CppPropertyAccess
 * @summary Performance benchmark: Bound C++ property get/set across scalars, strings, math, and containers.
 * @topic Performance
 */
int32 Perf_SetCppBool(int32 Loop, FAngelscriptPerfTarget& Target)
{
	for (int32 i = 0; i < Loop; ++i)
	{
		Target.BoolValue = ((i & 1) == 0);
	}
	return (Target.BoolValue ? 1 : 0) + Loop;
}

int32 Perf_GetCppBool(int32 Loop, FAngelscriptPerfTarget& Target)
{
	Target.BoolValue = true;
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		if (Target.BoolValue)
		{
			Acc += 1;
		}
	}
	return Acc;
}

int32 Perf_SetCppInt8(int32 Loop, FAngelscriptPerfTarget& Target)
{
	for (int32 i = 0; i < Loop; ++i)
	{
		Target.Int8Value = int8(i & 63);
	}
	return int32(Target.Int8Value) + Loop;
}

int32 Perf_GetCppInt8(int32 Loop, FAngelscriptPerfTarget& Target)
{
	Target.Int8Value = 7;
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		Acc += int32(Target.Int8Value);
	}
	return Acc;
}

int32 Perf_SetCppInt16(int32 Loop, FAngelscriptPerfTarget& Target)
{
	for (int32 i = 0; i < Loop; ++i)
	{
		Target.Int16Value = int16(i & 1023);
	}
	return int32(Target.Int16Value) + Loop;
}

int32 Perf_GetCppInt16(int32 Loop, FAngelscriptPerfTarget& Target)
{
	Target.Int16Value = 13;
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		Acc += int32(Target.Int16Value);
	}
	return Acc;
}

int32 Perf_SetCppInt32(int32 Loop, FAngelscriptPerfTarget& Target)
{
	for (int32 i = 0; i < Loop; ++i)
	{
		Target.Int32Value = i;
	}
	return Target.Int32Value + Loop;
}

int32 Perf_GetCppInt32(int32 Loop, FAngelscriptPerfTarget& Target)
{
	Target.Int32Value = 42;
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		Acc += Target.Int32Value;
	}
	return Acc;
}

int32 Perf_SetCppInt64(int32 Loop, FAngelscriptPerfTarget& Target)
{
	for (int32 i = 0; i < Loop; ++i)
	{
		Target.Int64Value = int64(i);
	}
	return int32(Target.Int64Value & 0x7FFFFFFF) + Loop;
}

int32 Perf_GetCppInt64(int32 Loop, FAngelscriptPerfTarget& Target)
{
	Target.Int64Value = 19;
	int64 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		Acc += Target.Int64Value;
	}
	return int32(Acc & 0x7FFFFFFF);
}

int32 Perf_SetCppUInt8(int32 Loop, FAngelscriptPerfTarget& Target)
{
	for (int32 i = 0; i < Loop; ++i)
	{
		Target.UInt8Value = uint8(i & 127);
	}
	return int32(Target.UInt8Value) + Loop;
}

int32 Perf_GetCppUInt8(int32 Loop, FAngelscriptPerfTarget& Target)
{
	Target.UInt8Value = 9;
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		Acc += int32(Target.UInt8Value);
	}
	return Acc;
}

int32 Perf_SetCppUInt16(int32 Loop, FAngelscriptPerfTarget& Target)
{
	for (int32 i = 0; i < Loop; ++i)
	{
		Target.UInt16Value = uint16(i & 1023);
	}
	return int32(Target.UInt16Value) + Loop;
}

int32 Perf_GetCppUInt16(int32 Loop, FAngelscriptPerfTarget& Target)
{
	Target.UInt16Value = 17;
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		Acc += int32(Target.UInt16Value);
	}
	return Acc;
}

int32 Perf_SetCppUInt32(int32 Loop, FAngelscriptPerfTarget& Target)
{
	for (int32 i = 0; i < Loop; ++i)
	{
		Target.UInt32Value = uint32(i);
	}
	return int32(Target.UInt32Value & 0x7FFFFFFF) + Loop;
}

int32 Perf_GetCppUInt32(int32 Loop, FAngelscriptPerfTarget& Target)
{
	Target.UInt32Value = 23;
	uint32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		Acc += Target.UInt32Value;
	}
	return int32(Acc & 0x7FFFFFFF);
}

int32 Perf_SetCppUInt64(int32 Loop, FAngelscriptPerfTarget& Target)
{
	for (int32 i = 0; i < Loop; ++i)
	{
		Target.UInt64Value = uint64(i);
	}
	return int32(Target.UInt64Value & 0x7FFFFFFF) + Loop;
}

int32 Perf_GetCppUInt64(int32 Loop, FAngelscriptPerfTarget& Target)
{
	Target.UInt64Value = 29;
	uint64 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		Acc += Target.UInt64Value;
	}
	return int32(Acc & 0x7FFFFFFF);
}

int32 Perf_SetCppFloat32(int32 Loop, FAngelscriptPerfTarget& Target)
{
	for (int32 i = 0; i < Loop; ++i)
	{
		Target.FloatValue = float32(i & 63) * 0.5f;
	}
	return int32(Target.FloatValue * 10.0f) + Loop;
}

int32 Perf_GetCppFloat32(int32 Loop, FAngelscriptPerfTarget& Target)
{
	Target.FloatValue = 0.5f;
	float32 Acc = 0.0f;
	for (int32 i = 0; i < Loop; ++i)
	{
		Acc += Target.FloatValue;
	}
	return int32(Acc);
}

int32 Perf_SetCppFloat64(int32 Loop, FAngelscriptPerfTarget& Target)
{
	for (int32 i = 0; i < Loop; ++i)
	{
		Target.DoubleValue = float64(i & 63) * 0.25;
	}
	return int32(Target.DoubleValue * 100.0) + Loop;
}

int32 Perf_GetCppFloat64(int32 Loop, FAngelscriptPerfTarget& Target)
{
	Target.DoubleValue = 1.25;
	float64 Acc = 0.0;
	for (int32 i = 0; i < Loop; ++i)
	{
		Acc += Target.DoubleValue;
	}
	return int32(Acc);
}

int32 Perf_SetCppName(int32 Loop, FAngelscriptPerfTarget& Target)
{
	FName NameVal("PerfName");
	for (int32 i = 0; i < Loop; ++i)
	{
		Target.NameValue = NameVal;
	}
	return (Target.NameValue == NameVal ? 1 : 0) + Loop;
}

int32 Perf_GetCppName(int32 Loop, FAngelscriptPerfTarget& Target)
{
	Target.NameValue = FName("PerfName");
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		FName Val = Target.NameValue;
		if (!Val.IsNone())
		{
			Acc += 1;
		}
	}
	return Acc;
}

int32 Perf_SetCppString(int32 Loop, FAngelscriptPerfTarget& Target)
{
	FString StrVal = "PerfString";
	for (int32 i = 0; i < Loop; ++i)
	{
		Target.StringValue = StrVal;
	}
	return Target.StringValue.Len() + Loop;
}

int32 Perf_GetCppString(int32 Loop, FAngelscriptPerfTarget& Target)
{
	Target.StringValue = "PerfString";
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		FString Val = Target.StringValue;
		Acc += Val.Len();
	}
	return Acc;
}

int32 Perf_SetCppVector(int32 Loop, FAngelscriptPerfTarget& Target)
{
	FVector VecVal(1.0, 2.0, 3.0);
	for (int32 i = 0; i < Loop; ++i)
	{
		Target.VectorValue = VecVal;
	}
	return int32(Target.VectorValue.X + Target.VectorValue.Y + Target.VectorValue.Z) + Loop;
}

int32 Perf_GetCppVector(int32 Loop, FAngelscriptPerfTarget& Target)
{
	Target.VectorValue = FVector(1.0, 2.0, 3.0);
	float64 Acc = 0.0;
	for (int32 i = 0; i < Loop; ++i)
	{
		FVector Val = Target.VectorValue;
		Acc += Val.X + Val.Y + Val.Z;
	}
	return int32(Acc);
}

int32 Perf_SetCppArray(int32 Loop, FAngelscriptPerfTarget& Target)
{
	TArray<int32> Src;
	Src.Add(1);
	Src.Add(2);
	Src.Add(3);
	Src.Add(4);
	for (int32 i = 0; i < Loop; ++i)
	{
		Target.ArrayValue = Src;
	}
	return Target.ArrayValue.Num() + Loop;
}

int32 Perf_GetCppArray(int32 Loop, FAngelscriptPerfTarget& Target)
{
	Target.ArrayValue.Empty();
	Target.ArrayValue.Add(1);
	Target.ArrayValue.Add(2);
	Target.ArrayValue.Add(3);
	Target.ArrayValue.Add(4);
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		TArray<int32> Val = Target.ArrayValue;
		Acc += Val.Num();
	}
	return Acc;
}

int32 Perf_SetCppArrayElement(int32 Loop, FAngelscriptPerfTarget& Target)
{
	Target.ArrayValue.Empty();
	Target.ArrayValue.Add(10);
	Target.ArrayValue.Add(20);
	Target.ArrayValue.Add(30);
	Target.ArrayValue.Add(40);
	for (int32 i = 0; i < Loop; ++i)
	{
		Target.ArrayValue[i & 3] = i;
	}
	return Target.ArrayValue[0] + Target.ArrayValue[1] + Target.ArrayValue[2] + Target.ArrayValue[3];
}

int32 Perf_GetCppArrayElement(int32 Loop, FAngelscriptPerfTarget& Target)
{
	Target.ArrayValue.Empty();
	Target.ArrayValue.Add(1);
	Target.ArrayValue.Add(2);
	Target.ArrayValue.Add(3);
	Target.ArrayValue.Add(4);
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		Acc += Target.ArrayValue[i & 3];
	}
	return Acc;
}

int32 Perf_SetCppMap(int32 Loop, FAngelscriptPerfTarget& Target)
{
	TMap<int32, int32> Src;
	Src.Add(0, 10);
	Src.Add(1, 20);
	Src.Add(2, 30);
	Src.Add(3, 40);
	for (int32 i = 0; i < Loop; ++i)
	{
		Target.MapValue = Src;
	}
	return Target.MapValue.Num() + Loop;
}

int32 Perf_GetCppMap(int32 Loop, FAngelscriptPerfTarget& Target)
{
	Target.MapValue.Empty();
	Target.MapValue.Add(0, 10);
	Target.MapValue.Add(1, 20);
	Target.MapValue.Add(2, 30);
	Target.MapValue.Add(3, 40);
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		TMap<int32, int32> Val = Target.MapValue;
		Acc += Val.Num();
	}
	return Acc;
}

int32 Perf_SetCppMapElement(int32 Loop, FAngelscriptPerfTarget& Target)
{
	Target.MapValue.Empty();
	Target.MapValue.Add(0, 1);
	Target.MapValue.Add(1, 2);
	Target.MapValue.Add(2, 3);
	Target.MapValue.Add(3, 4);
	for (int32 i = 0; i < Loop; ++i)
	{
		Target.MapValue[i & 3] = i;
	}
	return Target.MapValue[0] + Target.MapValue[1] + Target.MapValue[2] + Target.MapValue[3];
}

int32 Perf_GetCppMapElement(int32 Loop, FAngelscriptPerfTarget& Target)
{
	Target.MapValue.Empty();
	Target.MapValue.Add(0, 1);
	Target.MapValue.Add(1, 2);
	Target.MapValue.Add(2, 3);
	Target.MapValue.Add(3, 4);
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		Acc += Target.MapValue[i & 3];
	}
	return Acc;
}

int32 Perf_SetCppSet(int32 Loop, FAngelscriptPerfTarget& Target)
{
	TSet<int32> Src;
	Src.Add(1);
	Src.Add(2);
	Src.Add(3);
	Src.Add(4);
	for (int32 i = 0; i < Loop; ++i)
	{
		Target.SetValue = Src;
	}
	return Target.SetValue.Num() + Loop;
}

int32 Perf_GetCppSet(int32 Loop, FAngelscriptPerfTarget& Target)
{
	Target.SetValue.Empty();
	Target.SetValue.Add(1);
	Target.SetValue.Add(2);
	Target.SetValue.Add(3);
	Target.SetValue.Add(4);
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		TSet<int32> Val = Target.SetValue;
		Acc += Val.Num();
	}
	return Acc;
}

int32 Perf_SetCppText(int32 Loop, FAngelscriptPerfTarget& Target)
{
	FText Val = FText::FromString("PerfTextValue");
	for (int32 i = 0; i < Loop; ++i)
	{
		Target.TextValue = Val;
	}
	return Target.TextValue.ToString().Len() + Loop;
}

int32 Perf_GetCppText(int32 Loop, FAngelscriptPerfTarget& Target)
{
	Target.TextValue = FText::FromString("PerfTextValue");
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		FText Val = Target.TextValue;
		if (!Val.IsEmpty())
		{
			Acc += 1;
		}
	}
	return Acc;
}

int32 Perf_SetCppEnum(int32 Loop, FAngelscriptPerfTarget& Target)
{
	for (int32 i = 0; i < Loop; ++i)
	{
		Target.LegacyEnumValue = EPerfLegacyEnum(i & 3);
	}
	return int32(Target.LegacyEnumValue) + Loop;
}

int32 Perf_GetCppEnum(int32 Loop, FAngelscriptPerfTarget& Target)
{
	Target.LegacyEnumValue = EPerfLegacyEnum::Two;
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		Acc += int32(Target.LegacyEnumValue);
	}
	return Acc;
}

int32 Perf_SetCppEnumClass(int32 Loop, FAngelscriptPerfTarget& Target)
{
	for (int32 i = 0; i < Loop; ++i)
	{
		Target.EnumClassValue = EPerfEnumClass(i & 3);
	}
	return int32(Target.EnumClassValue) + Loop;
}

int32 Perf_GetCppEnumClass(int32 Loop, FAngelscriptPerfTarget& Target)
{
	Target.EnumClassValue = EPerfEnumClass::Gamma;
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		Acc += int32(Target.EnumClassValue);
	}
	return Acc;
}

int32 Perf_SetCppObject(int32 Loop, FAngelscriptPerfTarget& Target)
{
	UObject Obj = UObject::StaticClass();
	for (int32 i = 0; i < Loop; ++i)
	{
		Target.ObjectValue = ((i & 1) == 0) ? Obj : nullptr;
	}
	return (Target.ObjectValue != nullptr ? 1 : 0) + Loop;
}

int32 Perf_GetCppObject(int32 Loop, FAngelscriptPerfTarget& Target)
{
	Target.ObjectValue = UObject::StaticClass();
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		UObject Val = Target.ObjectValue;
		if (Val != nullptr)
		{
			Acc += 1;
		}
	}
	return Acc;
}

int32 Perf_SetCppClass(int32 Loop, FAngelscriptPerfTarget& Target)
{
	UClass Cls = UObject::StaticClass();
	for (int32 i = 0; i < Loop; ++i)
	{
		Target.ClassValue = ((i & 1) == 0) ? Cls : nullptr;
	}
	return (Target.ClassValue != nullptr ? 1 : 0) + Loop;
}

int32 Perf_GetCppClass(int32 Loop, FAngelscriptPerfTarget& Target)
{
	Target.ClassValue = UObject::StaticClass();
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		UClass Val = Target.ClassValue;
		if (Val != nullptr)
		{
			Acc += 1;
		}
	}
	return Acc;
}

int32 Perf_SetCppSubclass(int32 Loop, FAngelscriptPerfTarget& Target)
{
	TSubclassOf<UObject> SubCls = UObject::StaticClass();
	for (int32 i = 0; i < Loop; ++i)
	{
		Target.SubclassValue = SubCls;
	}
	return (Target.SubclassValue.Get() != nullptr ? 1 : 0) + Loop;
}

int32 Perf_GetCppSubclass(int32 Loop, FAngelscriptPerfTarget& Target)
{
	Target.SubclassValue = UObject::StaticClass();
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		TSubclassOf<UObject> Val = Target.SubclassValue;
		if (Val.Get() != nullptr)
		{
			Acc += 1;
		}
	}
	return Acc;
}
/** @end */
