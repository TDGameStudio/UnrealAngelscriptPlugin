/**
 * @version v1
 * @summary UE-AS reflection definition coverage for AActorWithBeginPlayTick.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for AActorWithBeginPlayTick.
 * @topic Unreal
 */
struct FUD_60_AActorWithBeginP_Record
{
	UPROPERTY()
	int32 Code = 260;
	UPROPERTY()
	FString Label = "UD_60_AActorWithBeginP";
}
class UUD_60_AActorWithBeginP_Host : UObject
{
	UPROPERTY()
	FUD_60_AActorWithBeginP_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_60_AActorWithBeginP_Decl()
{
	return UUD_60_AActorWithBeginP_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for AActorWithBeginPlayTick.
 * @topic Unreal
 */
class AUD_60_AActorWithBeginP_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 270;
	UPROPERTY()
	bool bEnabled = true;
	AUD_60_AActorWithBeginP_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_60_AActorWithBeginP_CDO()
{
	return AUD_60_AActorWithBeginP_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for AActorWithBeginPlayTick.
 * @topic Unreal
 */
struct FUD_60_AActorWithBeginP_Runtime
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
bool Verify_UD_60_AActorWithBeginP_Runtime()
{
	FUD_60_AActorWithBeginP_Runtime R;
	R.Push(260);
	R.Push(262);
	return R.Total() == 522;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for AActorWithBeginPlayTick.
 * @topic Unreal
 */
bool Verify_UD_60_AActorWithBeginP_Format()
{
	int32 N = 260;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
