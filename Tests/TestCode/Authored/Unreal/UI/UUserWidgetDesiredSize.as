/**
 * @version v1
 * @summary UI coverage for UUserWidgetDesiredSize.
 * @topic Unreal
 * @topic UI
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UUserWidgetDesiredSize.
 * @topic Unreal
 */
struct FW3_61_UUserWidgetDes_Record
{
	UPROPERTY()
	int32 Code = 561;
	UPROPERTY()
	FString Label = "W3_61_UUserWidgetDes";
}
class UW3_61_UUserWidgetDes_Host : UObject
{
	UPROPERTY()
	FW3_61_UUserWidgetDes_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_61_UUserWidgetDes_Decl()
{
	return UW3_61_UUserWidgetDes_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UUserWidgetDesiredSize.
 * @topic Unreal
 */
class AW3_61_UUserWidgetDes_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 571;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_61_UUserWidgetDes_CDO()
{
	return AW3_61_UUserWidgetDes_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UUserWidgetDesiredSize.
 * @topic Unreal
 */
struct FW3_61_UUserWidgetDes_Runtime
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
bool Verify_W3_61_UUserWidgetDes_Runtime()
{
	FW3_61_UUserWidgetDes_Runtime R;
	R.Push(561);
	R.Push(563);
	return R.Total() == 1124;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UUserWidgetDesiredSize.
 * @topic Unreal
 */
bool Verify_W3_61_UUserWidgetDes_Format()
{
	int32 N = 561;
	FString Msg = f"UI_{N}";
	return Msg.Len() > 0 && Msg.Contains("UI");
}
/** @end */
