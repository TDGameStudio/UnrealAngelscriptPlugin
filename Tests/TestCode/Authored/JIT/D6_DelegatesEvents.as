/**
 * @version v1
 * @summary StaticJIT D6: Dynamic delegates and multicast events.
 * @topic StaticJIT
 *
 * D6_DelegatesEvents // StaticJIT D6: Dynamic delegates and multicast events.
 */
/**
 * @begin D6_DelegatesEvents
 * @summary StaticJIT D6: Dynamic delegates and multicast events.
 * @topic StaticJIT
 */
DECLARE_DYNAMIC_DELEGATE_OneParam(FD6SingleDelegate, int32, Value);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FD6MultiEvent, int32, Delta);

class UD6Listener : UObject
{
	int32 Total = 0;

	UFUNCTION()
	void OnSingle(int32 Value)
	{
		Total += Value * 2;
	}

	UFUNCTION()
	void OnMultiA(int32 Delta)
	{
		Total += Delta;
	}

	UFUNCTION()
	void OnMultiB(int32 Delta)
	{
		Total += Delta * 10;
	}
}

int32 D6_DelegateAndEventDispatch(int32 Seed)
{
	UD6Listener Listener = Cast<UD6Listener>(NewObject(nullptr, UD6Listener::StaticClass()));
	FD6SingleDelegate SingleDel;
	SingleDel.BindUFunction(Listener, n"OnSingle");
	if (SingleDel.IsBound())
	{
		SingleDel.Execute(Seed);
	}
	SingleDel.Clear();
	int32 AfterClearBonus = SingleDel.IsBound() ? -100 : 1;

	FD6MultiEvent MultiEv;
	MultiEv.AddDynamic(Listener, n"OnMultiA");
	MultiEv.AddDynamic(Listener, n"OnMultiB");
	MultiEv.Broadcast(Seed + 1);
	MultiEv.Clear();
	return Listener.Total + AfterClearBonus;
}
/** @end */
