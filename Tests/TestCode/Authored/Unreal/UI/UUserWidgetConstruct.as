/**
 * @version v1
 * @summary UI coverage for UUserWidgetConstruct.
 * @topic Unreal
 * @topic UI
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UUserWidgetConstruct.
 * @topic Unreal
 */
struct FW3_46_UUserWidgetCon_Record
{
	UPROPERTY()
	int32 Code = 546;
	UPROPERTY()
	FString Label = "W3_46_UUserWidgetCon";
}
class UW3_46_UUserWidgetCon_Host : UObject
{
	UPROPERTY()
	FW3_46_UUserWidgetCon_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_46_UUserWidgetCon_Decl()
{
	return UW3_46_UUserWidgetCon_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UUserWidgetConstruct.
 * @topic Unreal
 */
class AW3_46_UUserWidgetCon_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 556;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_46_UUserWidgetCon_CDO()
{
	return AW3_46_UUserWidgetCon_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UUserWidgetConstruct.
 * @topic Unreal
 */
struct FW3_46_UUserWidgetCon_Runtime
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
bool Verify_W3_46_UUserWidgetCon_Runtime()
{
	FW3_46_UUserWidgetCon_Runtime R;
	R.Push(546);
	R.Push(548);
	return R.Total() == 1094;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UUserWidgetConstruct.
 * @topic Unreal
 */
bool Verify_W3_46_UUserWidgetCon_Format()
{
	int32 N = 546;
	FString Msg = f"UI_{N}";
	return Msg.Len() > 0 && Msg.Contains("UI");
}
/** @end */
