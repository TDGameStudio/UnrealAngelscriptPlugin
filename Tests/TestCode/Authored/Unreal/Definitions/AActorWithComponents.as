/**
 * @version v1
 * @summary UE-AS reflection definition coverage for AActorWithComponents.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for AActorWithComponents.
 * @topic Unreal
 */
struct FUD_64_AActorWithCompon_Record
{
	UPROPERTY()
	int32 Code = 264;
	UPROPERTY()
	FString Label = "UD_64_AActorWithCompon";
}
class UUD_64_AActorWithCompon_Host : UObject
{
	UPROPERTY()
	FUD_64_AActorWithCompon_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_64_AActorWithCompon_Decl()
{
	return UUD_64_AActorWithCompon_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for AActorWithComponents.
 * @topic Unreal
 */
class AUD_64_AActorWithCompon_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 274;
	UPROPERTY()
	bool bEnabled = true;
	AUD_64_AActorWithCompon_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_64_AActorWithCompon_CDO()
{
	return AUD_64_AActorWithCompon_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for AActorWithComponents.
 * @topic Unreal
 */
struct FUD_64_AActorWithCompon_Runtime
{
	TArray<int32> Samples;
	void Push(int32 V) { Samples.Add(V); }
	int32 Total() const
	{
		int32 Sum = 0;
		for (int32 V : Samples) { Sum += V; }
		return Sum;
	}
}
bool Verify_UD_64_AActorWithCompon_Runtime()
{
	FUD_64_AActorWithCompon_Runtime R;
	R.Push(264);
	R.Push(266);
	return R.Total() == 530;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for AActorWithComponents.
 * @topic Unreal
 */
bool Verify_UD_64_AActorWithCompon_Format()
{
	int32 N = 264;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
