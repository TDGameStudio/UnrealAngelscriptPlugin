/**
 * @summary HotReload VersionPair Before. Primitive delegate Execute(5) -> 15.
 * @topic HotReload, GameHost, Positive
 */

/**
 * @begin root
 * @summary HotReload VersionPair Before. Primitive delegate Execute(5) -> 15.
 */
// Retained after reload: FHotReloadPrimitiveSignal name, UHotReloadPrimitiveReceiver, HandlePrimitive, RunPrimitive.
// Replaced in After: extra bool/float/FString/FName parameters.
// Oracle: RunPrimitive -> 15. Extra vectors live in After (false/empty/non-Ready). FixtureIsolated.

/** Delegate FHotReloadPrimitiveSignal: carries (int Value) for this reload scenario. */
DECLARE_DYNAMIC_DELEGATE_RetVal_OneParam(int, FHotReloadPrimitiveSignal, int, Value);

UCLASS()
class UHotReloadPrimitiveReceiver : UObject
{
	/** Handles the primitive callback. */
	UFUNCTION()
	int HandlePrimitive(int Value)
	{
		int Result = Value + 10;
		UE_LOGFMT(HotReloadDelegateTests, Log, "Primitive V1 HandlePrimitive Value={} Result={}", Value, Result);
		return Result;
	}
}

/** Runs the primitive path and returns the observed result. */
int RunPrimitive(UHotReloadPrimitiveReceiver Receiver)
{
	UE_LOGFMT(HotReloadDelegateTests, Log, "Primitive V1 RunPrimitive: binding HandlePrimitive");
	FHotReloadPrimitiveSignal Signal;
	Signal.BindUFunction(Receiver, FName("HandlePrimitive"));
	int Result = Signal.Execute(5);
	UE_LOGFMT(HotReloadDelegateTests, Log, "Primitive V1 RunPrimitive Result={}", Result);
	return Result;
}
/** @end */

/**
 * @begin after
 * @parent root
 * @summary HotReload VersionPair After. Primitive signature expansion.
 */
/** Delegate FHotReloadPrimitiveSignal: carries (int Value, bool bEnabled, float Scale, const FString& Label, FName Tag) for this reload scenario. */
DECLARE_DYNAMIC_DELEGATE_RetVal_FiveParams(int, FHotReloadPrimitiveSignal, int, Value, bool, bEnabled, float, Scale, const FString&, Label, FName, Tag);

UCLASS()
class UHotReloadPrimitiveReceiver : UObject
{
	/** Handles the primitive callback. */
	UFUNCTION()
	int HandlePrimitive(int Value, bool bEnabled, float Scale, const FString& Label, FName Tag)
	{
		UE_LOGFMT(HotReloadDelegateTests, Log, "Primitive V2 HandlePrimitive Value={} bEnabled={} Scale={} Label={} Tag={}", Value, bEnabled, Scale, Label, Tag.ToString());
		int Result = Value;
		if (bEnabled)
		{
			Result += int(Scale * 10.0);
		}

		Result += Label.Len();
		if (Tag == FName("Ready"))
		{
			Result += 100;
		}

		UE_LOGFMT(HotReloadDelegateTests, Log, "Primitive V2 HandlePrimitive Result={}", Result);
		return Result;
	}
}

/** Runs the primitive path and returns the observed result. */
int RunPrimitive(UHotReloadPrimitiveReceiver Receiver)
{
	UE_LOGFMT(HotReloadDelegateTests, Log, "Primitive V2 RunPrimitive: binding HandlePrimitive");
	FHotReloadPrimitiveSignal Signal;
	Signal.BindUFunction(Receiver, FName("HandlePrimitive"));
	int Result = Signal.Execute(7, true, 2.5f, "Alpha", FName("Ready"));
	UE_LOGFMT(HotReloadDelegateTests, Log, "Primitive V2 RunPrimitive Result={}", Result);
	return Result;
}
/** @end */
