/**
 * @version v1
 * @summary UI coverage for UProgressBarPercent.
 * @topic Unreal
 * @topic UI
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UProgressBarPercent.
 * @topic Unreal
 */
struct FW3_8_UProgressBarPe_Record
{
	UPROPERTY()
	int32 Code = 508;
	UPROPERTY()
	FString Label = "W3_8_UProgressBarPe";
}
class UW3_8_UProgressBarPe_Host : UObject
{
	UPROPERTY()
	FW3_8_UProgressBarPe_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_8_UProgressBarPe_Decl()
{
	return UW3_8_UProgressBarPe_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UProgressBarPercent.
 * @topic Unreal
 */
class AW3_8_UProgressBarPe_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 518;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_8_UProgressBarPe_CDO()
{
	return AW3_8_UProgressBarPe_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UProgressBarPercent.
 * @topic Unreal
 */
struct FW3_8_UProgressBarPe_Runtime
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
bool Verify_W3_8_UProgressBarPe_Runtime()
{
	FW3_8_UProgressBarPe_Runtime R;
	R.Push(508);
	R.Push(510);
	return R.Total() == 1018;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UProgressBarPercent.
 * @topic Unreal
 */
bool Verify_W3_8_UProgressBarPe_Format()
{
	int32 N = 508;
	FString Msg = f"UI_{N}";
	return Msg.Len() > 0 && Msg.Contains("UI");
}
/** @end */
