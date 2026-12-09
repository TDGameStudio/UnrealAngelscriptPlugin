/**
 * @summary HotReload VersionPair Before. Payload Value only, Execute -> 12.
 * @topic HotReload, GameHost, Positive
 */

/**
 * @begin root
 * @summary HotReload VersionPair Before. Payload Value only, Execute -> 12.
 */
// Retained after reload: FHotReloadScriptPayload, FHotReloadScriptStructSignal, HandlePayload, RunPayload.
// Replaced in After: Bonus field; HandlePayload sums Value + Bonus.
// Oracle: Payload.Value 12 -> 12. Extra: default Value 0. FixtureIsolated.

USTRUCT()
struct FHotReloadScriptPayload
{
	UPROPERTY()
	int Value = 0;
}

/** Delegate FHotReloadScriptStructSignal: carries (const FHotReloadScriptPayload& Payload) for this reload scenario. */
DECLARE_DYNAMIC_DELEGATE_RetVal_OneParam(int, FHotReloadScriptStructSignal, const FHotReloadScriptPayload&, Payload);

UCLASS()
class UHotReloadScriptStructReceiver : UObject
{
	/** Handles the payload callback. */
	UFUNCTION()
	int HandlePayload(const FHotReloadScriptPayload& Payload)
	{
		UE_LOGFMT(HotReloadDelegateTests, Log, "ScriptStruct V1 HandlePayload Value={}", Payload.Value);
		return Payload.Value;
	}
}

/** Runs the payload path and returns the observed result. */
int RunPayload(UHotReloadScriptStructReceiver Receiver)
{
	UE_LOGFMT(HotReloadDelegateTests, Log, "ScriptStruct V1 RunPayload: building payload");
	FHotReloadScriptPayload Payload;
	Payload.Value = 12;

	FHotReloadScriptStructSignal Signal;
	Signal.BindUFunction(Receiver, FName("HandlePayload"));
	int Result = Signal.Execute(Payload);
	UE_LOGFMT(HotReloadDelegateTests, Log, "ScriptStruct V1 RunPayload Result={}", Result);
	return Result;
}
/** @end */

/**
 * @begin after
 * @parent root
 * @summary HotReload VersionPair After. Payload gains Bonus; struct object replaced.
 */
USTRUCT()
struct FHotReloadScriptPayload
{
	UPROPERTY()
	int Value = 0;

	UPROPERTY()
	int Bonus = 0;
}

/** Delegate FHotReloadScriptStructSignal: carries (const FHotReloadScriptPayload& Payload) for this reload scenario. */
DECLARE_DYNAMIC_DELEGATE_RetVal_OneParam(int, FHotReloadScriptStructSignal, const FHotReloadScriptPayload&, Payload);

UCLASS()
class UHotReloadScriptStructReceiver : UObject
{
	/** Handles the payload callback. */
	UFUNCTION()
	int HandlePayload(const FHotReloadScriptPayload& Payload)
	{
		int Result = Payload.Value + Payload.Bonus;
		UE_LOGFMT(HotReloadDelegateTests, Log, "ScriptStruct V2 HandlePayload Value={} Bonus={} Result={}", Payload.Value, Payload.Bonus, Result);
		return Result;
	}
}

/** Runs the payload path and returns the observed result. */
int RunPayload(UHotReloadScriptStructReceiver Receiver)
{
	UE_LOGFMT(HotReloadDelegateTests, Log, "ScriptStruct V2 RunPayload: building payload");
	FHotReloadScriptPayload Payload;
	Payload.Value = 20;
	Payload.Bonus = 22;

	FHotReloadScriptStructSignal Signal;
	Signal.BindUFunction(Receiver, FName("HandlePayload"));
	int Result = Signal.Execute(Payload);
	UE_LOGFMT(HotReloadDelegateTests, Log, "ScriptStruct V2 RunPayload Result={}", Result);
	return Result;
}
/** @end */
