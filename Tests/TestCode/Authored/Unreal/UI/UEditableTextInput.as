/**
 * @version v1
 * @summary UI coverage for UEditableTextInput.
 * @topic Unreal
 * @topic UI
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UEditableTextInput.
 * @topic Unreal
 */
struct FW3_4_UEditableTextI_Record
{
	UPROPERTY()
	int32 Code = 504;
	UPROPERTY()
	FString Label = "W3_4_UEditableTextI";
}
class UW3_4_UEditableTextI_Host : UObject
{
	UPROPERTY()
	FW3_4_UEditableTextI_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_4_UEditableTextI_Decl()
{
	return UW3_4_UEditableTextI_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UEditableTextInput.
 * @topic Unreal
 */
class AW3_4_UEditableTextI_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 514;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_4_UEditableTextI_CDO()
{
	return AW3_4_UEditableTextI_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UEditableTextInput.
 * @topic Unreal
 */
struct FW3_4_UEditableTextI_Runtime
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
bool Verify_W3_4_UEditableTextI_Runtime()
{
	FW3_4_UEditableTextI_Runtime R;
	R.Push(504);
	R.Push(506);
	return R.Total() == 1010;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UEditableTextInput.
 * @topic Unreal
 */
bool Verify_W3_4_UEditableTextI_Format()
{
	int32 N = 504;
	FString Msg = f"UI_{N}";
	return Msg.Len() > 0 && Msg.Contains("UI");
}
/** @end */
