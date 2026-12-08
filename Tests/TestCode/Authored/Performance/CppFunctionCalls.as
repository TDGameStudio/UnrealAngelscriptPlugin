/**
 * @version v1
 * @summary Performance benchmark: Bound C++ static and member function call overhead.
 * @topic Performance
 *
 * CppFunctionCalls // Performance benchmark: Bound C++ static and member function call overhead.
 */
/**
 * @begin CppFunctionCalls
 * @summary Performance benchmark: Bound C++ static and member function call overhead.
 * @topic Performance
 */
int32 Perf_StaticCppCall(int32 Loop, FAngelscriptPerfTarget& Target)
{
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		Acc += FAngelscriptPerfTarget::StaticFunction(i & 7);
	}
	return Acc;
}

int32 Perf_MemberCppCall(int32 Loop, FAngelscriptPerfTarget& Target)
{
	Target.Int32Value = 5;
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		Acc += Target.MemberFunction(i & 7);
	}
	return Acc;
}

int32 Perf_SetGetInt32Fn(int32 Loop, FAngelscriptPerfTarget& Target)
{
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		Target.SetInt32ValueFunction((i & 31) + 1);
		Acc += Target.GetInt32ValueFunction();
	}
	return Acc;
}

int32 Perf_SetGetFloat64Fn(int32 Loop, FAngelscriptPerfTarget& Target)
{
	float64 Acc = 0.0;
	for (int32 i = 0; i < Loop; ++i)
	{
		Target.SetDoubleValueFunction(float64((i & 15) + 1) * 0.5);
		Acc += Target.GetDoubleValueFunction();
	}
	return int32(Acc);
}

int32 Perf_SetGetVectorFn(int32 Loop, FAngelscriptPerfTarget& Target)
{
	FVector Vec(1.0, 2.0, 3.0);
	float64 Acc = 0.0;
	for (int32 i = 0; i < Loop; ++i)
	{
		Vec.X = float64(i & 7);
		Target.SetVectorValueFunction(Vec);
		FVector Out = Target.GetVectorValueFunction();
		Acc += Out.X + Out.Y + Out.Z;
	}
	return int32(Acc);
}

int32 Perf_SetGetNameFn(int32 Loop, FAngelscriptPerfTarget& Target)
{
	FName NameVal("PerfFnName");
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		Target.SetNameValueFunction(NameVal);
		FName Out = Target.GetNameValueFunction();
		if (!Out.IsNone())
		{
			Acc += 1;
		}
	}
	return Acc;
}

int32 Perf_SetGetStringFn(int32 Loop, FAngelscriptPerfTarget& Target)
{
	FString StrVal = "PerfFnString";
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		Target.SetStringValueFunction(StrVal);
		FString Out = Target.GetStringValueFunction();
		Acc += Out.Len();
	}
	return Acc;
}

int32 Perf_SetGetArrayFn(int32 Loop, FAngelscriptPerfTarget& Target)
{
	TArray<int32> Src;
	Src.Add(1);
	Src.Add(2);
	Src.Add(3);
	Src.Add(4);
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		Target.SetArrayValueFunction(Src);
		TArray<int32> Out = Target.GetArrayValueFunction();
		Acc += Out.Num();
	}
	return Acc;
}

int32 Perf_SetGetMapFn(int32 Loop, FAngelscriptPerfTarget& Target)
{
	TMap<int32, int32> Src;
	Src.Add(0, 10);
	Src.Add(1, 20);
	Src.Add(2, 30);
	Src.Add(3, 40);
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		Target.SetMapValueFunction(Src);
		TMap<int32, int32> Out = Target.GetMapValueFunction();
		Acc += Out.Num();
	}
	return Acc;
}

int32 Perf_SetGetTextFn(int32 Loop, FAngelscriptPerfTarget& Target)
{
	FText Val = FText::FromString("PerfFnText");
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		Target.SetTextValueFunction(Val);
		FText Out = Target.GetTextValueFunction();
		if (!Out.IsEmpty())
		{
			Acc += 1;
		}
	}
	return Acc;
}

int32 Perf_SetGetEnumFn(int32 Loop, FAngelscriptPerfTarget& Target)
{
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		Target.SetEnumClassValueFunction(EPerfEnumClass(i & 3));
		Acc += int32(Target.GetEnumClassValueFunction());
	}
	return Acc;
}

int32 Perf_SetGetObjectFn(int32 Loop, FAngelscriptPerfTarget& Target)
{
	UObject Obj = UObject::StaticClass();
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		Target.SetObjectValueFunction(Obj);
		if (Target.GetObjectValueFunction() != nullptr)
		{
			Acc += 1;
		}
	}
	return Acc;
}

int32 Perf_SetGetClassFn(int32 Loop, FAngelscriptPerfTarget& Target)
{
	UClass Cls = UObject::StaticClass();
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		Target.SetClassValueFunction(Cls);
		if (Target.GetClassValueFunction() != nullptr)
		{
			Acc += 1;
		}
	}
	return Acc;
}

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPerfIntEvent, int32, Value);

class UPerfDelegateReceiver : UObject
{
	int32 Total = 0;

	UFUNCTION()
	void HandleValue(int32 Value)
	{
		Total += (Value & 15) + 1;
	}
}

int32 Perf_DelegateBroadcast(int32 Loop)
{
	UPerfDelegateReceiver Recv = Cast<UPerfDelegateReceiver>(NewObject(nullptr, UPerfDelegateReceiver::StaticClass()));
	Recv.Total = 0;
	FPerfIntEvent OnValue;
	OnValue.AddDynamic(Recv, FName("HandleValue"));
	for (int32 i = 0; i < Loop; ++i)
	{
		OnValue.Broadcast(i);
	}
	return Recv.Total;
}

class UPerfEventBase : UObject
{
	UFUNCTION(BlueprintEvent)
	int32 ComputeEvent(int32 X) const
	{
		return X;
	}
}

class UPerfEventDerived : UPerfEventBase
{
	UFUNCTION(BlueprintOverride)
	int32 ComputeEvent(int32 X) const
	{
		return ((X & 31) * 3) + 7;
	}
}

int32 Perf_UFunctionProcessEvent(int32 Loop)
{
	UPerfEventDerived Der = Cast<UPerfEventDerived>(NewObject(nullptr, UPerfEventDerived::StaticClass()));
	UPerfEventBase Base = Der;
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		Acc += Base.ComputeEvent(i);
	}
	return Acc;
}
/** @end */
