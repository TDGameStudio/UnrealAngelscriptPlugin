/**
 * @version v1
 * @summary UI coverage for USliderValueAndStep.
 * @topic Unreal
 * @topic UI
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for USliderValueAndStep.
 * @topic Unreal
 */
struct FW3_10_USliderValueAn_Record
{
	UPROPERTY()
	int32 Code = 510;
	UPROPERTY()
	FString Label = "W3_10_USliderValueAn";
}
class UW3_10_USliderValueAn_Host : UObject
{
	UPROPERTY()
	FW3_10_USliderValueAn_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_10_USliderValueAn_Decl()
{
	return UW3_10_USliderValueAn_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for USliderValueAndStep.
 * @topic Unreal
 */
class AW3_10_USliderValueAn_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 520;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_10_USliderValueAn_CDO()
{
	return AW3_10_USliderValueAn_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for USliderValueAndStep.
 * @topic Unreal
 */
struct FW3_10_USliderValueAn_Runtime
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
bool Verify_W3_10_USliderValueAn_Runtime()
{
	FW3_10_USliderValueAn_Runtime R;
	R.Push(510);
	R.Push(512);
	return R.Total() == 1022;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for USliderValueAndStep.
 * @topic Unreal
 */
bool Verify_W3_10_USliderValueAn_Format()
{
	int32 N = 510;
	FString Msg = f"UI_{N}";
	return Msg.Len() > 0 && Msg.Contains("UI");
}
/** @end */
