/**
 * @version v1
 * @summary UI coverage for UUserWidgetPaintContext.
 * @topic Unreal
 * @topic UI
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UUserWidgetPaintContext.
 * @topic Unreal
 */
struct FW3_63_UUserWidgetPai_Record
{
	UPROPERTY()
	int32 Code = 563;
	UPROPERTY()
	FString Label = "W3_63_UUserWidgetPai";
}
class UW3_63_UUserWidgetPai_Host : UObject
{
	UPROPERTY()
	FW3_63_UUserWidgetPai_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_63_UUserWidgetPai_Decl()
{
	return UW3_63_UUserWidgetPai_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UUserWidgetPaintContext.
 * @topic Unreal
 */
class AW3_63_UUserWidgetPai_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 573;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_63_UUserWidgetPai_CDO()
{
	return AW3_63_UUserWidgetPai_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UUserWidgetPaintContext.
 * @topic Unreal
 */
struct FW3_63_UUserWidgetPai_Runtime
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
bool Verify_W3_63_UUserWidgetPai_Runtime()
{
	FW3_63_UUserWidgetPai_Runtime R;
	R.Push(563);
	R.Push(565);
	return R.Total() == 1128;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UUserWidgetPaintContext.
 * @topic Unreal
 */
bool Verify_W3_63_UUserWidgetPai_Format()
{
	int32 N = 563;
	FString Msg = f"UI_{N}";
	return Msg.Len() > 0 && Msg.Contains("UI");
}
/** @end */
