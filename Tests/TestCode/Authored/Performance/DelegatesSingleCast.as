/**
 * @version v1
 * @summary Performance benchmarks: Single-cast dynamic delegate Execute, ExecuteIfBound, RetVal, and Bind/Clear churn.
 * @topic Performance
 *
 * DelegatesSingleCast // Single-cast delegate dispatch and bind/clear churn benchmarks.
 */
/**
 * @begin DelegatesSingleCast
 * @summary Single-cast delegate dispatch and bind/clear churn benchmarks.
 * @topic Performance
 */
DECLARE_DYNAMIC_DELEGATE_OneParam(FPerfSingleInt, int32, Value);
DECLARE_DYNAMIC_DELEGATE_RetVal_OneParam(int32, FPerfSingleRetInt, int32, Value);

UCLASS()
class UPerfSingleDelReceiver : UObject
{
	int32 Acc = 0;

	UFUNCTION()
	void HandleInt(int32 Value)
	{
		Acc += (Value & 7);
	}

	UFUNCTION()
	int32 TransformInt(int32 Value)
	{
		return (Value & 15) + 1;
	}
}

int32 Perf_SingleDelegate_Execute(int32 Loop)
{
	UPerfSingleDelReceiver Recv = Cast<UPerfSingleDelReceiver>(NewObject(GetTransientPackage(), UPerfSingleDelReceiver::StaticClass()));
	FPerfSingleInt Del;
	Del.BindUFunction(Recv, FName("HandleInt"));
	for (int32 i = 0; i < Loop; ++i)
	{
		Del.Execute(i);
	}
	return Recv.Acc;
}

int32 Perf_SingleDelegate_ExecuteIfBound(int32 Loop)
{
	UPerfSingleDelReceiver Recv = Cast<UPerfSingleDelReceiver>(NewObject(GetTransientPackage(), UPerfSingleDelReceiver::StaticClass()));
	FPerfSingleInt Del;
	Del.BindUFunction(Recv, FName("HandleInt"));
	for (int32 i = 0; i < Loop; ++i)
	{
		Del.ExecuteIfBound(i);
	}
	return Recv.Acc;
}

int32 Perf_SingleDelegate_UnboundIfBound(int32 Loop)
{
	FPerfSingleInt Del;
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		Del.ExecuteIfBound(i);
		Acc += (i & 1);
	}
	return Acc;
}

int32 Perf_SingleDelegate_RetVal(int32 Loop)
{
	UPerfSingleDelReceiver Recv = Cast<UPerfSingleDelReceiver>(NewObject(GetTransientPackage(), UPerfSingleDelReceiver::StaticClass()));
	FPerfSingleRetInt Del;
	Del.BindUFunction(Recv, FName("TransformInt"));
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		Acc += Del.Execute(i);
	}
	return Acc;
}

int32 DoOneSingleBindClear(FPerfSingleInt& Del, UPerfSingleDelReceiver Recv)
{
	Del.BindUFunction(Recv, FName("HandleInt"));
	int32 Hit = Del.IsBound() ? 1 : 0;
	Del.Clear();
	return Hit;
}

int32 Perf_SingleDelegate_BindUnbindChurn(int32 Loop)
{
	UPerfSingleDelReceiver Recv = Cast<UPerfSingleDelReceiver>(NewObject(GetTransientPackage(), UPerfSingleDelReceiver::StaticClass()));
	FPerfSingleInt Del;
	int32 BoundHits = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		BoundHits += DoOneSingleBindClear(Del, Recv);
	}
	return BoundHits;
}
/** @end */
