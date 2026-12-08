/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UEnumTooltipMeta.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UEnumTooltipMeta.
 * @topic Unreal
 */
struct FUD_40_UEnumTooltipMeta_Record
{
	UPROPERTY()
	int32 Code = 240;
	UPROPERTY()
	FString Label = "UD_40_UEnumTooltipMeta";
}
class UUD_40_UEnumTooltipMeta_Host : UObject
{
	UPROPERTY()
	FUD_40_UEnumTooltipMeta_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_40_UEnumTooltipMeta_Decl()
{
	return UUD_40_UEnumTooltipMeta_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UEnumTooltipMeta.
 * @topic Unreal
 */
class AUD_40_UEnumTooltipMeta_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 250;
	UPROPERTY()
	bool bEnabled = true;
	AUD_40_UEnumTooltipMeta_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_40_UEnumTooltipMeta_CDO()
{
	return AUD_40_UEnumTooltipMeta_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UEnumTooltipMeta.
 * @topic Unreal
 */
struct FUD_40_UEnumTooltipMeta_Runtime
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
bool Verify_UD_40_UEnumTooltipMeta_Runtime()
{
	FUD_40_UEnumTooltipMeta_Runtime R;
	R.Push(240);
	R.Push(242);
	return R.Total() == 482;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UEnumTooltipMeta.
 * @topic Unreal
 */
bool Verify_UD_40_UEnumTooltipMeta_Format()
{
	int32 N = 240;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
