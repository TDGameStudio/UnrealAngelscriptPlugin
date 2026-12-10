/**
 * @summary Dynamic delegate reentrant Broadcast across chained events.
 * @topic Unreal, Features, GameTest, UnrealApiBind, RuntimeTest
 */

/**
 * @begin copy-isolation-and-reentrant-broadcast
 * @summary Verify chained reentrant Broadcast and multi-round dispatch.
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FReentrantEvent, int32, Depth);

UCLASS()
class UReentrantHost : UObject
{
	UPROPERTY()
	FReentrantEvent OnStep;

	UPROPERTY()
	FReentrantEvent OnNested;

	int32 Calls = 0;
	int32 NestedCalls = 0;

	UFUNCTION()
	void OnFirst(int32 Depth)
	{
		Calls += Depth;
		if (Depth == 1)
		{
			OnNested.Broadcast(2);
		}
	}

	UFUNCTION()
	void OnSecond(int32 Depth)
	{
		NestedCalls += Depth;
	}
}

int VerifyGroup()
{
	UReentrantHost Host = Cast<UReentrantHost>(NewObject(GetTransientPackage(), UReentrantHost::StaticClass()));
	Host.OnStep.AddDynamic(Host, FName("OnFirst"));
	Host.OnNested.AddDynamic(Host, FName("OnSecond"));
	Host.OnStep.Broadcast(1);

	if (Host.Calls != 1 || Host.NestedCalls != 2) return 1;
	return 0;
}
/** @end */
