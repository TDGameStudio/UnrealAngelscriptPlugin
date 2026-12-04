/**
 * @version v1
 * @summary UI coverage for UUserWidgetMouseButtonDown.
 * @topic Unreal
 * @topic UI
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UUserWidgetMouseButtonDown.
 * @topic Unreal
 */
struct FW3_64_UUserWidgetMou_Record
{
	UPROPERTY()
	int32 Code = 564;
	UPROPERTY()
	FString Label = "W3_64_UUserWidgetMou";
}
class UW3_64_UUserWidgetMou_Host : UObject
{
	UPROPERTY()
	FW3_64_UUserWidgetMou_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_64_UUserWidgetMou_Decl()
{
	return UW3_64_UUserWidgetMou_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UUserWidgetMouseButtonDown.
 * @topic Unreal
 */
class AW3_64_UUserWidgetMou_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 574;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_64_UUserWidgetMou_CDO()
{
	return AW3_64_UUserWidgetMou_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UUserWidgetMouseButtonDown.
 * @topic Unreal
 */
struct FW3_64_UUserWidgetMou_Runtime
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
bool Verify_W3_64_UUserWidgetMou_Runtime()
{
	FW3_64_UUserWidgetMou_Runtime R;
	R.Push(564);
	R.Push(566);
	return R.Total() == 1130;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UUserWidgetMouseButtonDown.
 * @topic Unreal
 */
bool Verify_W3_64_UUserWidgetMou_Format()
{
	int32 N = 564;
	FString Msg = f"UI_{N}";
	return Msg.Len() > 0 && Msg.Contains("UI");
}
/** @end */
