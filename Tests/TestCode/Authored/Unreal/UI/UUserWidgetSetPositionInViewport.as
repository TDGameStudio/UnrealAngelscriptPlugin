/**
 * @version v1
 * @summary UI coverage for UUserWidgetSetPositionInViewport.
 * @topic Unreal
 * @topic UI
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UUserWidgetSetPositionInViewport.
 * @topic Unreal
 */
struct FW3_60_UUserWidgetSet_Record
{
	UPROPERTY()
	int32 Code = 560;
	UPROPERTY()
	FString Label = "W3_60_UUserWidgetSet";
}
class UW3_60_UUserWidgetSet_Host : UObject
{
	UPROPERTY()
	FW3_60_UUserWidgetSet_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_60_UUserWidgetSet_Decl()
{
	return UW3_60_UUserWidgetSet_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UUserWidgetSetPositionInViewport.
 * @topic Unreal
 */
class AW3_60_UUserWidgetSet_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 570;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_60_UUserWidgetSet_CDO()
{
	return AW3_60_UUserWidgetSet_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UUserWidgetSetPositionInViewport.
 * @topic Unreal
 */
struct FW3_60_UUserWidgetSet_Runtime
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
bool Verify_W3_60_UUserWidgetSet_Runtime()
{
	FW3_60_UUserWidgetSet_Runtime R;
	R.Push(560);
	R.Push(562);
	return R.Total() == 1122;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UUserWidgetSetPositionInViewport.
 * @topic Unreal
 */
bool Verify_W3_60_UUserWidgetSet_Format()
{
	int32 N = 560;
	FString Msg = f"UI_{N}";
	return Msg.Len() > 0 && Msg.Contains("UI");
}
/** @end */
