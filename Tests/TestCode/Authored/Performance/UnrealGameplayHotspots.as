/**
 * @version v1
 * @summary Performance benchmark: Real-world Unreal gameplay hotspots (TArray foreach/sort, TMap large lookup, FTransform/FQuat chain, f-string, TWeakObjectPtr).
 * @topic Performance
 *
 * UnrealGameplayHotspots // Performance benchmark: Real-world Unreal gameplay hotspots.
 */
/**
 * @begin UnrealGameplayHotspots
 * @summary Performance benchmark: Real-world Unreal gameplay hotspots.
 * @topic Performance
 */
int32 Perf_ArrayForeachAndSort(int32 Loop)
{
	TArray<int32> Arr;
	Arr.Reserve(64);
	int32 Acc = 0;
	for (int32 iter = 0; iter < Loop; ++iter)
	{
		Arr.Empty();
		for (int32 k = 0; k < 64; ++k)
		{
			Arr.Add((k * 37 + iter) & 127);
		}
		for (int32 V : Arr)
		{
			Acc += V;
		}
		Arr.Sort();
		Acc += Arr[0] + Arr[63];
	}
	return Acc;
}

int32 Perf_MapLargeLookup(int32 Loop)
{
	TMap<int32, int32> Map;
	for (int32 k = 0; k < 512; ++k)
	{
		Map.Add(k, (k * 13) + 5);
	}
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		int32 Key = (i * 17) & 511;
		int32 Found = 0;
		if (Map.Find(Key, Found))
		{
			Acc += Found;
		}
	}
	return Acc;
}

int32 Perf_TransformQuatChain(int32 Loop)
{
	FQuat Rot(FVector(0.0, 0.0, 1.0), 0.25);
	FTransform BaseXf(Rot, FVector(10.0, -5.0, 2.0), FVector(1.0, 1.0, 1.0));
	FTransform StepXf(FQuat::Identity, FVector(1.0, 2.0, 0.5), FVector(1.0, 1.0, 1.0));
	FVector Pt(1.0, 0.0, 0.0);
	float64 Acc = 0.0;
	for (int32 i = 0; i < Loop; ++i)
	{
		FTransform Combined = BaseXf * StepXf;
		FVector Out = Combined.TransformPosition(Pt);
		Acc += Out.X + Out.Y + Out.Z;
		Pt.X = float64(i & 7) + 1.0;
	}
	return int32(Acc);
}

int32 Perf_FormatString(int32 Loop)
{
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		FString S = FString::Format("Entity_{}_HP_{}", i & 63, i & 255);
		Acc += S.Len();
	}
	return Acc;
}

int32 Perf_WeakObjectPtrResolve(int32 Loop)
{
	TWeakObjectPtr<UObject> WeakObj(UObject::StaticClass());
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		if (WeakObj.IsValid())
		{
			UObject Obj = WeakObj.Get();
			if (Obj != nullptr)
			{
				Acc += 1;
			}
		}
	}
	return Acc;
}
/** @end */
