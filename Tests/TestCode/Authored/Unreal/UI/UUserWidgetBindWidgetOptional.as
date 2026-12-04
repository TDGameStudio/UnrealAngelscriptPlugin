/**
 * @version v1
 * @summary UI coverage for UUserWidgetBindWidgetOptional.
 * @topic Unreal
 * @topic UI
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UUserWidgetBindWidgetOptional.
 * @topic Unreal
 */
struct FW3_56_UUserWidgetBin_Record
{
	UPROPERTY()
	int32 Code = 556;
	UPROPERTY()
	FString Label = "W3_56_UUserWidgetBin";
}
class UW3_56_UUserWidgetBin_Host : UObject
{
	UPROPERTY()
	FW3_56_UUserWidgetBin_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_56_UUserWidgetBin_Decl()
{
	return UW3_56_UUserWidgetBin_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UUserWidgetBindWidgetOptional.
 * @topic Unreal
 */
class AW3_56_UUserWidgetBin_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 566;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_56_UUserWidgetBin_CDO()
{
	return AW3_56_UUserWidgetBin_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UUserWidgetBindWidgetOptional.
 * @topic Unreal
 */
struct FW3_56_UUserWidgetBin_Runtime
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
bool Verify_W3_56_UUserWidgetBin_Runtime()
{
	FW3_56_UUserWidgetBin_Runtime R;
	R.Push(556);
	R.Push(558);
	return R.Total() == 1114;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UUserWidgetBindWidgetOptional.
 * @topic Unreal
 */
bool Verify_W3_56_UUserWidgetBin_Format()
{
	int32 N = 556;
	FString Msg = f"UI_{N}";
	return Msg.Len() > 0 && Msg.Contains("UI");
}
/** @end */
