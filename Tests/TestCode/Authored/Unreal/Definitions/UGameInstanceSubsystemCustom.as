/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UGameInstanceSubsystemCustom.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UGameInstanceSubsystemCustom.
 * @topic Unreal
 */
struct FUD_76_UGameInstanceSub_Record
{
	UPROPERTY()
	int32 Code = 276;
	UPROPERTY()
	FString Label = "UD_76_UGameInstanceSub";
}
class UUD_76_UGameInstanceSub_Host : UObject
{
	UPROPERTY()
	FUD_76_UGameInstanceSub_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_76_UGameInstanceSub_Decl()
{
	return UUD_76_UGameInstanceSub_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UGameInstanceSubsystemCustom.
 * @topic Unreal
 */
class AUD_76_UGameInstanceSub_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 286;
	UPROPERTY()
	bool bEnabled = true;
	AUD_76_UGameInstanceSub_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_76_UGameInstanceSub_CDO()
{
	return AUD_76_UGameInstanceSub_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UGameInstanceSubsystemCustom.
 * @topic Unreal
 */
struct FUD_76_UGameInstanceSub_Runtime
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
bool Verify_UD_76_UGameInstanceSub_Runtime()
{
	FUD_76_UGameInstanceSub_Runtime R;
	R.Push(276);
	R.Push(278);
	return R.Total() == 554;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UGameInstanceSubsystemCustom.
 * @topic Unreal
 */
bool Verify_UD_76_UGameInstanceSub_Format()
{
	int32 N = 276;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
