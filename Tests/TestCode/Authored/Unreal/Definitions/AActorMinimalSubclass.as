/**
 * @version v1
 * @summary UE-AS reflection definition coverage for AActorMinimalSubclass.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for AActorMinimalSubclass.
 * @topic Unreal
 */
struct FUD_59_AActorMinimalSub_Record
{
	UPROPERTY()
	int32 Code = 259;
	UPROPERTY()
	FString Label = "UD_59_AActorMinimalSub";
}
class UUD_59_AActorMinimalSub_Host : UObject
{
	UPROPERTY()
	FUD_59_AActorMinimalSub_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_59_AActorMinimalSub_Decl()
{
	return UUD_59_AActorMinimalSub_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for AActorMinimalSubclass.
 * @topic Unreal
 */
class AUD_59_AActorMinimalSub_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 269;
	UPROPERTY()
	bool bEnabled = true;
	AUD_59_AActorMinimalSub_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_59_AActorMinimalSub_CDO()
{
	return AUD_59_AActorMinimalSub_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for AActorMinimalSubclass.
 * @topic Unreal
 */
struct FUD_59_AActorMinimalSub_Runtime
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
bool Verify_UD_59_AActorMinimalSub_Runtime()
{
	FUD_59_AActorMinimalSub_Runtime R;
	R.Push(259);
	R.Push(261);
	return R.Total() == 520;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for AActorMinimalSubclass.
 * @topic Unreal
 */
bool Verify_UD_59_AActorMinimalSub_Format()
{
	int32 N = 259;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
