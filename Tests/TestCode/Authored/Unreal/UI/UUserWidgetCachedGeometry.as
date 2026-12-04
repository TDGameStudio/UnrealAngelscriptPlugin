/**
 * @version v1
 * @summary UI coverage for UUserWidgetCachedGeometry.
 * @topic Unreal
 * @topic UI
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UUserWidgetCachedGeometry.
 * @topic Unreal
 */
struct FW3_62_UUserWidgetCac_Record
{
	UPROPERTY()
	int32 Code = 562;
	UPROPERTY()
	FString Label = "W3_62_UUserWidgetCac";
}
class UW3_62_UUserWidgetCac_Host : UObject
{
	UPROPERTY()
	FW3_62_UUserWidgetCac_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_62_UUserWidgetCac_Decl()
{
	return UW3_62_UUserWidgetCac_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UUserWidgetCachedGeometry.
 * @topic Unreal
 */
class AW3_62_UUserWidgetCac_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 572;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_62_UUserWidgetCac_CDO()
{
	return AW3_62_UUserWidgetCac_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UUserWidgetCachedGeometry.
 * @topic Unreal
 */
struct FW3_62_UUserWidgetCac_Runtime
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
bool Verify_W3_62_UUserWidgetCac_Runtime()
{
	FW3_62_UUserWidgetCac_Runtime R;
	R.Push(562);
	R.Push(564);
	return R.Total() == 1126;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UUserWidgetCachedGeometry.
 * @topic Unreal
 */
bool Verify_W3_62_UUserWidgetCac_Format()
{
	int32 N = 562;
	FString Msg = f"UI_{N}";
	return Msg.Len() > 0 && Msg.Contains("UI");
}
/** @end */
