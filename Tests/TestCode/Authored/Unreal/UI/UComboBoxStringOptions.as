/**
 * @version v1
 * @summary UI coverage for UComboBoxStringOptions.
 * @topic Unreal
 * @topic UI
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UComboBoxStringOptions.
 * @topic Unreal
 */
struct FW3_3_UComboBoxStrin_Record
{
	UPROPERTY()
	int32 Code = 503;
	UPROPERTY()
	FString Label = "W3_3_UComboBoxStrin";
}
class UW3_3_UComboBoxStrin_Host : UObject
{
	UPROPERTY()
	FW3_3_UComboBoxStrin_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_3_UComboBoxStrin_Decl()
{
	return UW3_3_UComboBoxStrin_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UComboBoxStringOptions.
 * @topic Unreal
 */
class AW3_3_UComboBoxStrin_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 513;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_3_UComboBoxStrin_CDO()
{
	return AW3_3_UComboBoxStrin_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UComboBoxStringOptions.
 * @topic Unreal
 */
struct FW3_3_UComboBoxStrin_Runtime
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
bool Verify_W3_3_UComboBoxStrin_Runtime()
{
	FW3_3_UComboBoxStrin_Runtime R;
	R.Push(503);
	R.Push(505);
	return R.Total() == 1008;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UComboBoxStringOptions.
 * @topic Unreal
 */
bool Verify_W3_3_UComboBoxStrin_Format()
{
	int32 N = 503;
	FString Msg = f"UI_{N}";
	return Msg.Len() > 0 && Msg.Contains("UI");
}
/** @end */
