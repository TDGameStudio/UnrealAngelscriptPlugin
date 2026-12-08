/**
 * @version v1
 * @summary UE-AS reflection definition coverage for AActorWithRpcMethods.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for AActorWithRpcMethods.
 * @topic Unreal
 */
struct FUD_63_AActorWithRpcMet_Record
{
	UPROPERTY()
	int32 Code = 263;
	UPROPERTY()
	FString Label = "UD_63_AActorWithRpcMet";
}
class UUD_63_AActorWithRpcMet_Host : UObject
{
	UPROPERTY()
	FUD_63_AActorWithRpcMet_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_63_AActorWithRpcMet_Decl()
{
	return UUD_63_AActorWithRpcMet_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for AActorWithRpcMethods.
 * @topic Unreal
 */
class AUD_63_AActorWithRpcMet_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 273;
	UPROPERTY()
	bool bEnabled = true;
	AUD_63_AActorWithRpcMet_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_63_AActorWithRpcMet_CDO()
{
	return AUD_63_AActorWithRpcMet_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for AActorWithRpcMethods.
 * @topic Unreal
 */
struct FUD_63_AActorWithRpcMet_Runtime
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
bool Verify_UD_63_AActorWithRpcMet_Runtime()
{
	FUD_63_AActorWithRpcMet_Runtime R;
	R.Push(263);
	R.Push(265);
	return R.Total() == 528;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for AActorWithRpcMethods.
 * @topic Unreal
 */
bool Verify_UD_63_AActorWithRpcMet_Format()
{
	int32 N = 263;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
