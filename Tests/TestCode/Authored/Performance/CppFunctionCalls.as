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
/** @end */
