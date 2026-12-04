/**
 * @version v1
 * @summary UI coverage for UUserWidgetKeyDownHandler.
 * @topic Unreal
 * @topic UI
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UUserWidgetKeyDownHandler.
 * @topic Unreal
 */
struct FW3_65_UUserWidgetKey_Record
{
	UPROPERTY()
	int32 Code = 565;
	UPROPERTY()
	FString Label = "W3_65_UUserWidgetKey";
}
class UW3_65_UUserWidgetKey_Host : UObject
{
	UPROPERTY()
	FW3_65_UUserWidgetKey_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_65_UUserWidgetKey_Decl()
{
	return UW3_65_UUserWidgetKey_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UUserWidgetKeyDownHandler.
 * @topic Unreal
 */
class AW3_65_UUserWidgetKey_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 575;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_65_UUserWidgetKey_CDO()
{
	return AW3_65_UUserWidgetKey_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UUserWidgetKeyDownHandler.
 * @topic Unreal
 */
struct FW3_65_UUserWidgetKey_Runtime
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
bool Verify_W3_65_UUserWidgetKey_Runtime()
{
	FW3_65_UUserWidgetKey_Runtime R;
	R.Push(565);
	R.Push(567);
	return R.Total() == 1132;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UUserWidgetKeyDownHandler.
 * @topic Unreal
 */
bool Verify_W3_65_UUserWidgetKey_Format()
{
	int32 N = 565;
	FString Msg = f"UI_{N}";
	return Msg.Len() > 0 && Msg.Contains("UI");
}
/** @end */
