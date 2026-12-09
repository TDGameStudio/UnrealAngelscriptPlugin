/**
 * @version v1
 * @summary Performance benchmarks: Multicast dynamic delegate fan-out (0/1/4/16 listeners) and Add/Clear churn.
 * @topic Performance
 *
 * DelegatesMulticast // Multicast delegate fan-out and add/remove churn benchmarks.
 */
/**
 * @begin DelegatesMulticast
 * @summary Multicast delegate fan-out and add/remove churn benchmarks.
 * @topic Performance
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FPerfMultiFanout, int32, Value);

UCLASS()
class UPerfMultiFanoutReceiver : UObject
{
	int32 Acc = 0;

	UFUNCTION()
	void HandleValue(int32 Value)
	{
		Acc += (Value & 7);
	}
}

void AddPerfFanoutListener(FPerfMultiFanout& Ev, UPerfMultiFanoutReceiver R)
{
	Ev.AddDynamic(R, FName("HandleValue"));
}

int32 DoOneAddClear(FPerfMultiFanout& Ev, UPerfMultiFanoutReceiver Recv)
{
	Ev.AddDynamic(Recv, FName("HandleValue"));
	int32 Hit = Ev.IsBound() ? 1 : 0;
	Ev.Clear();
	return Hit;
}

int32 Perf_MultiDelegate_Broadcast0(int32 Loop)
{
	FPerfMultiFanout Ev;
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		if (Ev.IsBound()) Ev.Broadcast(i);
		Acc += (i & 1);
	}
	return Acc;
}

int32 Perf_MultiDelegate_BroadcastN(int32 Loop, int32 ListenerCount)
{
	FPerfMultiFanout Ev;
	UPerfMultiFanoutReceiver R = Cast<UPerfMultiFanoutReceiver>(NewObject(GetTransientPackage(), UPerfMultiFanoutReceiver::StaticClass()));
	for (int32 k = 0; k < ListenerCount; ++k)
	{
		AddPerfFanoutListener(Ev, R);
	}
	for (int32 i = 0; i < Loop; ++i)
	{
		Ev.Broadcast(i);
	}
	return R.Acc;
}

int32 Perf_MultiDelegate_Broadcast1(int32 Loop) { return Perf_MultiDelegate_BroadcastN(Loop, 1); }
int32 Perf_MultiDelegate_Broadcast4(int32 Loop) { return Perf_MultiDelegate_BroadcastN(Loop, 4); }
int32 Perf_MultiDelegate_Broadcast16(int32 Loop) { return Perf_MultiDelegate_BroadcastN(Loop, 16); }

int32 Perf_MultiDelegate_AddRemoveChurn(int32 Loop)
{
	UPerfMultiFanoutReceiver Recv = Cast<UPerfMultiFanoutReceiver>(NewObject(GetTransientPackage(), UPerfMultiFanoutReceiver::StaticClass()));
	FPerfMultiFanout Ev;
	int32 Hits = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		Hits += DoOneAddClear(Ev, Recv);
	}
	return Hits;
}
/** @end */
