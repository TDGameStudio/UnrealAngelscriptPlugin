/**
 * @summary Dynamic delegates passing FString, FName, UENUM, TArray, TMap, and UObject parameters.
 * @topic Unreal, Features, GameTest, UnrealApiBind, RuntimeTest
 */

/**
 * @begin string-enum-container-object-params
 * @summary Verify FString, FName, UENUM, TArray<int32>, TMap<FName, int32>, and UObject parameters.
 */
UENUM()
enum EDelPriority
{
	Low,
	Normal,
	High
}

DECLARE_DYNAMIC_DELEGATE_FourParams(
	FComplexParamDel,
	FString, Message,
	EDelPriority, Priority,
	const TArray<int32>&, Values,
	UObject, Sender);

DECLARE_DYNAMIC_DELEGATE_RetVal_OneParam(int32, FMapSumDel, const TMap<FName, int32>&, Weights);

UCLASS()
class UComplexParamReceiver : UObject
{
	FString LastMsg;
	EDelPriority LastPriority = EDelPriority::Low;
	int32 ArraySum = 0;
	UObject LastSender = nullptr;

	UFUNCTION()
	void OnComplex(FString Message, EDelPriority Priority, const TArray<int32>& Values, UObject Sender)
	{
		LastMsg = Message;
		LastPriority = Priority;
		LastSender = Sender;
		for (int32 V : Values) ArraySum += V;
	}

	UFUNCTION()
	int32 SumWeights(const TMap<FName, int32>& Weights)
	{
		int32 Total = 0;
		for (auto It : Weights) Total += It.Value;
		return Total;
	}
}

int VerifyGroup()
{
	UComplexParamReceiver R = Cast<UComplexParamReceiver>(NewObject(GetTransientPackage(), UComplexParamReceiver::StaticClass()));

	TArray<int32> Arr;
	Arr.Add(3);
	Arr.Add(7);
	Arr.Add(11);

	FComplexParamDel D1;
	D1.BindUFunction(R, FName("OnComplex"));
	D1.Execute("Hello", EDelPriority::High, Arr, R);
	if (R.LastMsg != "Hello" || R.LastPriority != EDelPriority::High || R.ArraySum != 21 || R.LastSender != R) return 1;

	TMap<FName, int32> Map;
	Map.Add(FName("A"), 5);
	Map.Add(FName("B"), 9);
	FMapSumDel D2;
	D2.BindUFunction(R, FName("SumWeights"));
	if (D2.Execute(Map) != 14) return 2;
	return 0;
}
/** @end */
