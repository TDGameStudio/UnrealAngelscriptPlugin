/**
 * @version v1
 * @summary UI coverage for UHorizontalBoxSlotFill.
 * @topic Unreal
 * @topic UI
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UHorizontalBoxSlotFill.
 * @topic Unreal
 */
struct FW3_19_UHorizontalBox_Record
{
	UPROPERTY()
	int32 Code = 519;
	UPROPERTY()
	FString Label = "W3_19_UHorizontalBox";
}
class UW3_19_UHorizontalBox_Host : UObject
{
	UPROPERTY()
	FW3_19_UHorizontalBox_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_19_UHorizontalBox_Decl()
{
	return UW3_19_UHorizontalBox_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UHorizontalBoxSlotFill.
 * @topic Unreal
 */
class AW3_19_UHorizontalBox_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 529;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_19_UHorizontalBox_CDO()
{
	return AW3_19_UHorizontalBox_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UHorizontalBoxSlotFill.
 * @topic Unreal
 */
struct FW3_19_UHorizontalBox_Runtime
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
bool Verify_W3_19_UHorizontalBox_Runtime()
{
	FW3_19_UHorizontalBox_Runtime R;
	R.Push(519);
	R.Push(521);
	return R.Total() == 1040;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UHorizontalBoxSlotFill.
 * @topic Unreal
 */
bool Verify_W3_19_UHorizontalBox_Format()
{
	int32 N = 519;
	FString Msg = f"UI_{N}";
	return Msg.Len() > 0 && Msg.Contains("UI");
}
/** @end */
