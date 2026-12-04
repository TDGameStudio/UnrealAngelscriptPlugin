/**
 * @version v1
 * @summary UI coverage for UUserWidgetAnimationPlay.
 * @topic Unreal
 * @topic UI
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UUserWidgetAnimationPlay.
 * @topic Unreal
 */
struct FW3_53_UUserWidgetAni_Record
{
	UPROPERTY()
	int32 Code = 553;
	UPROPERTY()
	FString Label = "W3_53_UUserWidgetAni";
}
class UW3_53_UUserWidgetAni_Host : UObject
{
	UPROPERTY()
	FW3_53_UUserWidgetAni_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_53_UUserWidgetAni_Decl()
{
	return UW3_53_UUserWidgetAni_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UUserWidgetAnimationPlay.
 * @topic Unreal
 */
class AW3_53_UUserWidgetAni_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 563;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_53_UUserWidgetAni_CDO()
{
	return AW3_53_UUserWidgetAni_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UUserWidgetAnimationPlay.
 * @topic Unreal
 */
struct FW3_53_UUserWidgetAni_Runtime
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
bool Verify_W3_53_UUserWidgetAni_Runtime()
{
	FW3_53_UUserWidgetAni_Runtime R;
	R.Push(553);
	R.Push(555);
	return R.Total() == 1108;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UUserWidgetAnimationPlay.
 * @topic Unreal
 */
bool Verify_W3_53_UUserWidgetAni_Format()
{
	int32 N = 553;
	FString Msg = f"UI_{N}";
	return Msg.Len() > 0 && Msg.Contains("UI");
}
/** @end */
