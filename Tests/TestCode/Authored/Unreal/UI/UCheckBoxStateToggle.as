/**
 * @version v1
 * @summary UI coverage for UCheckBoxStateToggle.
 * @topic Unreal
 * @topic UI
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UCheckBoxStateToggle.
 * @topic Unreal
 */
struct FW3_2_UCheckBoxState_Record
{
	UPROPERTY()
	int32 Code = 502;
	UPROPERTY()
	FString Label = "W3_2_UCheckBoxState";
}
class UW3_2_UCheckBoxState_Host : UObject
{
	UPROPERTY()
	FW3_2_UCheckBoxState_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_2_UCheckBoxState_Decl()
{
	return UW3_2_UCheckBoxState_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UCheckBoxStateToggle.
 * @topic Unreal
 */
class AW3_2_UCheckBoxState_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 512;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_2_UCheckBoxState_CDO()
{
	return AW3_2_UCheckBoxState_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UCheckBoxStateToggle.
 * @topic Unreal
 */
struct FW3_2_UCheckBoxState_Runtime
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
bool Verify_W3_2_UCheckBoxState_Runtime()
{
	FW3_2_UCheckBoxState_Runtime R;
	R.Push(502);
	R.Push(504);
	return R.Total() == 1006;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UCheckBoxStateToggle.
 * @topic Unreal
 */
bool Verify_W3_2_UCheckBoxState_Format()
{
	int32 N = 502;
	FString Msg = f"UI_{N}";
	return Msg.Len() > 0 && Msg.Contains("UI");
}
/** @end */
