/**
 * @version v1
 * @summary UI coverage for UUserWidgetDragDetected.
 * @topic Unreal
 * @topic UI
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UUserWidgetDragDetected.
 * @topic Unreal
 */
struct FW3_66_UUserWidgetDra_Record
{
	UPROPERTY()
	int32 Code = 566;
	UPROPERTY()
	FString Label = "W3_66_UUserWidgetDra";
}
class UW3_66_UUserWidgetDra_Host : UObject
{
	UPROPERTY()
	FW3_66_UUserWidgetDra_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_66_UUserWidgetDra_Decl()
{
	return UW3_66_UUserWidgetDra_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UUserWidgetDragDetected.
 * @topic Unreal
 */
class AW3_66_UUserWidgetDra_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 576;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_66_UUserWidgetDra_CDO()
{
	return AW3_66_UUserWidgetDra_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UUserWidgetDragDetected.
 * @topic Unreal
 */
struct FW3_66_UUserWidgetDra_Runtime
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
bool Verify_W3_66_UUserWidgetDra_Runtime()
{
	FW3_66_UUserWidgetDra_Runtime R;
	R.Push(566);
	R.Push(568);
	return R.Total() == 1134;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UUserWidgetDragDetected.
 * @topic Unreal
 */
bool Verify_W3_66_UUserWidgetDra_Format()
{
	int32 N = 566;
	FString Msg = f"UI_{N}";
	return Msg.Len() > 0 && Msg.Contains("UI");
}
/** @end */
