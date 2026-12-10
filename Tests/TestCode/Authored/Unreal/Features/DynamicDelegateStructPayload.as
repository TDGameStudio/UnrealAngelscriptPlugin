/**
 * @summary Dynamic delegates passing plain and nested USTRUCT payloads by value and const ref.
 * @topic Unreal, Features, GameTest, UnrealApiBind, RuntimeTest
 */

/**
 * @begin nested-ustruct-value-and-const-ref
 * @summary Pass nested USTRUCT containing FVector, FString, and TArray<int32> through single and multicast delegates.
 */
USTRUCT()
struct FInnerMetric
{
	UPROPERTY() FVector Pos;
	UPROPERTY() TArray<int32> Samples;
}

USTRUCT()
struct FOuterPayload
{
	UPROPERTY() FString Name;
	UPROPERTY() FInnerMetric Metric;
}

DECLARE_DYNAMIC_DELEGATE_OneParam(FStructByValDel, FOuterPayload, Payload);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FStructConstRefMulti, const FOuterPayload&, Payload);

UCLASS()
class UStructPayloadReceiver : UObject
{
	FString LastName;
	int32 SampleSum = 0;
	float64 LastX = 0.0;

	UFUNCTION()
	void OnByVal(FOuterPayload Payload)
	{
		LastName = Payload.Name;
		LastX = Payload.Metric.Pos.X;
		for (int32 S : Payload.Metric.Samples) SampleSum += S;
	}

	UFUNCTION()
	void OnConstRef(const FOuterPayload& Payload)
	{
		LastName = Payload.Name + "_Ref";
		for (int32 S : Payload.Metric.Samples) SampleSum += S;
	}
}

int VerifyGroup()
{
	UStructPayloadReceiver R = Cast<UStructPayloadReceiver>(NewObject(GetTransientPackage(), UStructPayloadReceiver::StaticClass()));

	FOuterPayload P;
	P.Name = "Packet";
	P.Metric.Pos = FVector(9.0, 2.0, 1.0);
	P.Metric.Samples.Add(10);
	P.Metric.Samples.Add(20);

	FStructByValDel D1;
	D1.BindUFunction(R, FName("OnByVal"));
	D1.Execute(P);
	if (R.LastName != "Packet" || R.LastX != 9.0 || R.SampleSum != 30) return 1;

	FStructConstRefMulti M1;
	M1.AddDynamic(R, FName("OnConstRef"));
	M1.Broadcast(P);
	if (R.LastName != "Packet_Ref" || R.SampleSum != 60) return 2;
	return 0;
}
/** @end */
