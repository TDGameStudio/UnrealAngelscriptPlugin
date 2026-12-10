/**
 * @summary Dynamic single-cast and multicast delegate round-trip probes between C++ and AngelScript.
 * @topic Unreal, RoundTrip, GameTest
 */

/**
 * @begin DynamicCombineDelegateRoundTrip
 * @summary Dynamic delegate with return value binds an AngelScript UFUNCTION and returns computed int32 values.
 */
DECLARE_DYNAMIC_DELEGATE_RetVal_TwoParams(int32, FScriptInteropCombineDelegate, int32, A, int32, B);

UCLASS()
class UInteropCombineReceiver : UObject
{
	UPROPERTY()
	int32 CallCount = 0;

	UFUNCTION()
	int32 AddAndTrack(int32 A, int32 B)
	{
		CallCount += 1;
		return A + B;
	}
}

bool DynamicCombineDelegateRoundTrip()
{
	UInteropCombineReceiver Receiver = Cast<UInteropCombineReceiver>(NewObject(GetTransientPackage(), UInteropCombineReceiver::StaticClass()));
	if (Receiver == nullptr)
	{
		return false;
	}

	FScriptInteropCombineDelegate Combine;
	if (Combine.IsBound())
	{
		return false;
	}

	Combine.BindUFunction(Receiver, FName("AddAndTrack"));
	if (!Combine.IsBound())
	{
		return false;
	}

	int32 FirstResult = Combine.Execute(17, 25);
	int32 SecondResult = Combine.Execute(-5, 12);
	Combine.Clear();
	return !Combine.IsBound() && FirstResult == 42 && SecondResult == 7 && Receiver.CallCount == 2;
}
/** @end */

/**
 * @begin MulticastNotifyBroadcastToMultipleReceivers
 * @summary C++ BroadcastNotify delivers int32 and FString arguments to multiple AngelScript listeners and respects Clear.
 */
UCLASS()
class UInteropNotifyListener : UObject
{
	UPROPERTY()
	int32 LastCode = 0;

	UPROPERTY()
	FString LastTag;

	UPROPERTY()
	int32 HitCount = 0;

	UFUNCTION()
	void OnNotified(int32 Code, const FString& Tag)
	{
		LastCode = Code;
		LastTag = Tag;
		HitCount += 1;
	}
}

bool MulticastNotifyBroadcastToMultipleReceivers()
{
	UAngelscriptInteropDelegateHost Host = Cast<UAngelscriptInteropDelegateHost>(NewObject(GetTransientPackage(), UAngelscriptInteropDelegateHost::StaticClass()));
	UInteropNotifyListener First = Cast<UInteropNotifyListener>(NewObject(GetTransientPackage(), UInteropNotifyListener::StaticClass()));
	UInteropNotifyListener Second = Cast<UInteropNotifyListener>(NewObject(GetTransientPackage(), UInteropNotifyListener::StaticClass()));
	if (Host == nullptr || First == nullptr || Second == nullptr)
	{
		return false;
	}

	Host.AddNotifyListener(First, FName("OnNotified"));
	Host.AddNotifyListener(Second, FName("OnNotified"));

	Host.BroadcastNotify(101, "alpha");
	if (First.LastCode != 101 || First.LastTag != "alpha" || First.HitCount != 1)
	{
		return false;
	}
	if (Second.LastCode != 101 || Second.LastTag != "alpha" || Second.HitCount != 1)
	{
		return false;
	}

	Host.ClearNotifyListeners();
	Host.AddNotifyListener(Second, FName("OnNotified"));
	Host.BroadcastNotify(202, "beta");

	return First.HitCount == 1
		&& First.LastCode == 101
		&& Second.HitCount == 2
		&& Second.LastCode == 202
		&& Second.LastTag == "beta";
}
/** @end */
