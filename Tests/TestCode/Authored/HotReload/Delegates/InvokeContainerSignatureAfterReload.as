/**
 * @summary HotReload VersionPair Before. TArray<int> Values only.
 * @topic HotReload, GameHost, Positive
 */

/**
 * @begin root
 * @summary HotReload VersionPair Before. TArray<int> Values only.
 */
// Retained after reload: FHotReloadContainerSignal name, UHotReloadContainerReceiver, HandleContainers, RunContainers.
// Replaced in After: Vectors, Scores, Tags parameters.
// Oracle: Values {3,4} -> 9. Extra: empty array is not the C++ Execute path. FixtureIsolated.

/** Delegate FHotReloadContainerSignal: carries (TArray<int> Values) for this reload scenario. */
DECLARE_DYNAMIC_DELEGATE_RetVal_OneParam(int, FHotReloadContainerSignal, TArray<int>, Values);

UCLASS()
class UHotReloadContainerReceiver : UObject
{
	/** Handles the containers callback. */
	UFUNCTION()
	int HandleContainers(TArray<int> Values)
	{
		int Result = Values.Num() + Values[0] + Values[1];
		UE_LOGFMT(HotReloadDelegateTests, Log, "Container V1 HandleContainers Values.Num={} First={} Second={} Result={}", Values.Num(), Values[0], Values[1], Result);
		return Result;
	}
}

/** Runs the containers path and returns the observed result. */
int RunContainers(UHotReloadContainerReceiver Receiver)
{
	UE_LOGFMT(HotReloadDelegateTests, Log, "Container V1 RunContainers: building Values");
	TArray<int> Values;
	Values.Add(3);
	Values.Add(4);

	FHotReloadContainerSignal Signal;
	Signal.BindUFunction(Receiver, FName("HandleContainers"));
	int Result = Signal.Execute(Values);
	UE_LOGFMT(HotReloadDelegateTests, Log, "Container V1 RunContainers Result={}", Result);
	return Result;
}
/** @end */

/**
 * @begin after
 * @parent root
 * @summary HotReload VersionPair After. Container parameter expansion.
 */
/** Delegate FHotReloadContainerSignal: carries (TArray<int> Values, TArray<FVector> Vectors, TMap<FString, int> Scores, TSet<FName> Tags) for this reload scenario. */
DECLARE_DYNAMIC_DELEGATE_RetVal_FourParams(int, FHotReloadContainerSignal, TArray<int>, Values, TArray<FVector>, Vectors, TMap<FString, int>, Scores, TSet<FName>, Tags);

UCLASS()
class UHotReloadContainerReceiver : UObject
{
	/** Handles the containers callback. */
	UFUNCTION()
	int HandleContainers(TArray<int> Values, TArray<FVector> Vectors, TMap<FString, int> Scores, TSet<FName> Tags)
	{
		UE_LOGFMT(HotReloadDelegateTests, Log, "Container V2 HandleContainers Values.Num={} Vectors.Num={} Scores.Num={} Tags.Num={}", Values.Num(), Vectors.Num(), Scores.Num(), Tags.Num());
		int AlphaScore = 0;
		Scores.Find("Alpha", AlphaScore);

		int BetaScore = 0;
		Scores.Find("Beta", BetaScore);

		int Result = Values.Num() + Values[0] + Values[1];
		Result += int(Vectors[0].X + Vectors[1].Y);
		Result += AlphaScore + BetaScore;
		Result += Tags.Contains(FName("Ready")) ? 100 : 0;
		Result += Tags.Contains(FName("Missing")) ? 1000 : 0;
		UE_LOGFMT(HotReloadDelegateTests, Log, "Container V2 HandleContainers AlphaScore={} BetaScore={} HasReady={} HasMissing={} Result={}", AlphaScore, BetaScore, Tags.Contains(FName("Ready")), Tags.Contains(FName("Missing")), Result);
		return Result;
	}
}

/** Runs the containers path and returns the observed result. */
int RunContainers(UHotReloadContainerReceiver Receiver)
{
	UE_LOGFMT(HotReloadDelegateTests, Log, "Container V2 RunContainers: building containers");
	TArray<int> Values;
	Values.Add(5);
	Values.Add(6);

	TArray<FVector> Vectors;
	Vectors.Add(FVector(7.0, 0.0, 0.0));
	Vectors.Add(FVector(0.0, 8.0, 0.0));

	TMap<FString, int> Scores;
	Scores.Add("Alpha", 9);
	Scores.Add("Beta", 10);

	TSet<FName> Tags;
	Tags.Add(FName("Ready"));
	Tags.Add(FName("Live"));

	FHotReloadContainerSignal Signal;
	Signal.BindUFunction(Receiver, FName("HandleContainers"));
	int Result = Signal.Execute(Values, Vectors, Scores, Tags);
	UE_LOGFMT(HotReloadDelegateTests, Log, "Container V2 RunContainers Result={}", Result);
	return Result;
}
/** @end */
