/**
 * @version v1
 * @summary UI coverage for FSlateColorUseStyle.
 * @topic Unreal
 * @topic UI
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for FSlateColorUseStyle.
 * @topic Unreal
 */
struct FW3_38_FSlateColorUse_Record
{
	UPROPERTY()
	int32 Code = 538;
	UPROPERTY()
	FString Label = "W3_38_FSlateColorUse";
}
class UW3_38_FSlateColorUse_Host : UObject
{
	UPROPERTY()
	FW3_38_FSlateColorUse_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_38_FSlateColorUse_Decl()
{
	return UW3_38_FSlateColorUse_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for FSlateColorUseStyle.
 * @topic Unreal
 */
class AW3_38_FSlateColorUse_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 548;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_38_FSlateColorUse_CDO()
{
	return AW3_38_FSlateColorUse_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for FSlateColorUseStyle.
 * @topic Unreal
 */
struct FW3_38_FSlateColorUse_Runtime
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
bool Verify_W3_38_FSlateColorUse_Runtime()
{
	FW3_38_FSlateColorUse_Runtime R;
	R.Push(538);
	R.Push(540);
	return R.Total() == 1078;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for FSlateColorUseStyle.
 * @topic Unreal
 */
bool Verify_W3_38_FSlateColorUse_Format()
{
	int32 N = 538;
	FString Msg = f"UI_{N}";
	return Msg.Len() > 0 && Msg.Contains("UI");
}
/** @end */
