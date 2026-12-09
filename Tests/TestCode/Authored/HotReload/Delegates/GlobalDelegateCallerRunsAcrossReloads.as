/**
 * @summary HotReload VersionPair Version_01. Global caller binds HandleCompute.
 * @topic HotReload, GameHost, Positive
 */

/**
 * @begin root
 * @summary HotReload VersionPair Version_01. Global caller binds HandleCompute.
 */
/** Delegate FHotReloadGlobalCompute: carries (int Value) for this reload scenario. */
DECLARE_DYNAMIC_DELEGATE_RetVal_OneParam(int, FHotReloadGlobalCompute, int, Value);

UCLASS()
class UHotReloadGlobalDelegateReceiver : UObject
{
	/** Handles the compute callback. */
	UFUNCTION()
	int HandleCompute(int Value)
	{
		return Value + 2;
	}
}

/** Runs the global path and returns the observed result. */
int RunGlobal(UHotReloadGlobalDelegateReceiver Receiver, int Value)
{
	FHotReloadGlobalCompute Compute;
	Compute.BindUFunction(Receiver, FName("HandleCompute"));
	return Compute.Execute(Value);
}
/** @end */

/**
 * @begin version-02
 * @parent root
 * @summary HotReload VersionPair Version_02. Soft body update of HandleCompute.
 */
/** Delegate FHotReloadGlobalCompute: carries (int Value) for this reload scenario. */
DECLARE_DYNAMIC_DELEGATE_RetVal_OneParam(int, FHotReloadGlobalCompute, int, Value);

UCLASS()
class UHotReloadGlobalDelegateReceiver : UObject
{
	/** Handles the compute callback. */
	UFUNCTION()
	int HandleCompute(int Value)
	{
		return Value * 3;
	}
}

/** Runs the global path and returns the observed result. */
int RunGlobal(UHotReloadGlobalDelegateReceiver Receiver, int Value)
{
	FHotReloadGlobalCompute Compute;
	Compute.BindUFunction(Receiver, FName("HandleCompute"));
	return Compute.Execute(Value);
}
/** @end */

/**
 * @begin version-03
 * @parent version-02
 * @summary HotReload VersionPair Version_03. Delegate and RunGlobal gain Bonus.
 */
/** Delegate FHotReloadGlobalCompute: carries (int Value, int Bonus) for this reload scenario. */
DECLARE_DYNAMIC_DELEGATE_RetVal_TwoParams(int, FHotReloadGlobalCompute, int, Value, int, Bonus);

UCLASS()
class UHotReloadGlobalDelegateReceiver : UObject
{
	/** Handles the compute callback. */
	UFUNCTION()
	int HandleCompute(int Value, int Bonus)
	{
		return Value + Bonus + 4;
	}
}

/** Runs the global path and returns the observed result. */
int RunGlobal(UHotReloadGlobalDelegateReceiver Receiver, int Value, int Bonus)
{
	FHotReloadGlobalCompute Compute;
	Compute.BindUFunction(Receiver, FName("HandleCompute"));
	return Compute.Execute(Value, Bonus);
}
/** @end */
