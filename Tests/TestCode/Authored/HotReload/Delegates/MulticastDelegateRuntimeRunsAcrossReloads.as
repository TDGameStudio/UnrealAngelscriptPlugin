/**
 * @summary HotReload VersionPair Before. Multicast add, broadcast, unbind, clear.
 * @topic HotReload, GameHost, Positive
 */

/**
 * @begin root
 * @summary HotReload VersionPair Before. Multicast add, broadcast, unbind, clear.
 */
// Retained after reload: FHotReloadMulticastSignal, OnSignal, HandlerA/HandlerB names, RunMulticast control flow.
// Replaced in After: HandlerA Value*2, HandlerB Value*20, expected counts 4/40 then 4/100.
// Oracle: RunMulticast returns 1. Error codes 10/20/30/40/50 on failed steps.
// FixtureIsolated.

/** Event FHotReloadMulticastSignal: carries (int Value) for this reload scenario. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FHotReloadMulticastSignal, int, Value);

UCLASS()
class AHotReloadDelegateRuntimeMulticastActor : AActor
{
	UPROPERTY()
	FHotReloadMulticastSignal OnSignal;

	UPROPERTY()
	int CountA = 0;

	UPROPERTY()
	int CountB = 0;

	/** Handles the r a callback. */
	UFUNCTION()
	void HandlerA(int Value)
	{
		CountA += Value;
	}

	/** Handles the r b callback. */
	UFUNCTION()
	void HandlerB(int Value)
	{
		CountB += Value * 10;
	}

	/** Runs the multicast path and returns the observed result. */
	UFUNCTION()
	int RunMulticast()
	{
		OnSignal.Clear();
		CountA = 0;
		CountB = 0;

		uint64 HandleA = OnSignal.AddDynamic(this, FName("HandlerA"));
		OnSignal.AddDynamic(this, FName("HandlerB"));
		if (!OnSignal.IsBound())
			return 10;

		OnSignal.Broadcast(2);
		if (CountA != 2 || CountB != 20)
			return 20;

		OnSignal.Remove(HandleA);
		OnSignal.Broadcast(3);
		if (CountA != 2 || CountB != 50)
			return 30;

		OnSignal.Clear();
		if (OnSignal.IsBound())
			return 40;

		OnSignal.Broadcast(5);
		return (CountA == 2 && CountB == 50) ? 1 : 50;
	}
}
/** @end */

/**
 * @begin after
 * @parent root
 * @summary HotReload VersionPair After. Same multicast sequence with scaled handlers.
 */
/** Event FHotReloadMulticastSignal: carries (int Value) for this reload scenario. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FHotReloadMulticastSignal, int, Value);

UCLASS()
class AHotReloadDelegateRuntimeMulticastActor : AActor
{
	UPROPERTY()
	FHotReloadMulticastSignal OnSignal;

	UPROPERTY()
	int CountA = 0;

	UPROPERTY()
	int CountB = 0;

	/** Handles the r a callback. */
	UFUNCTION()
	void HandlerA(int Value)
	{
		CountA += Value * 2;
	}

	/** Handles the r b callback. */
	UFUNCTION()
	void HandlerB(int Value)
	{
		CountB += Value * 20;
	}

	/** Runs the multicast path and returns the observed result. */
	UFUNCTION()
	int RunMulticast()
	{
		OnSignal.Clear();
		CountA = 0;
		CountB = 0;

		uint64 HandleA = OnSignal.AddDynamic(this, FName("HandlerA"));
		OnSignal.AddDynamic(this, FName("HandlerB"));
		if (!OnSignal.IsBound())
			return 10;

		OnSignal.Broadcast(2);
		if (CountA != 4 || CountB != 40)
			return 20;

		OnSignal.Remove(HandleA);
		OnSignal.Broadcast(3);
		if (CountA != 4 || CountB != 100)
			return 30;

		OnSignal.Clear();
		if (OnSignal.IsBound())
			return 40;

		OnSignal.Broadcast(5);
		return (CountA == 4 && CountB == 100) ? 1 : 50;
	}
}
/** @end */
