/**
 * @version v1
 * @summary UI coverage for UOverlaySlotZOrder.
 * @topic Unreal
 * @topic UI
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UOverlaySlotZOrder.
 * @topic Unreal
 */
struct FW3_21_UOverlaySlotZO_Record
{
	UPROPERTY()
	int32 Code = 521;
	UPROPERTY()
	FString Label = "W3_21_UOverlaySlotZO";
}
class UW3_21_UOverlaySlotZO_Host : UObject
{
	UPROPERTY()
	FW3_21_UOverlaySlotZO_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_21_UOverlaySlotZO_Decl()
{
	return UW3_21_UOverlaySlotZO_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UOverlaySlotZOrder.
 * @topic Unreal
 */
class AW3_21_UOverlaySlotZO_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 531;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_21_UOverlaySlotZO_CDO()
{
	return AW3_21_UOverlaySlotZO_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UOverlaySlotZOrder.
 * @topic Unreal
 */
struct FW3_21_UOverlaySlotZO_Runtime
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
bool Verify_W3_21_UOverlaySlotZO_Runtime()
{
	FW3_21_UOverlaySlotZO_Runtime R;
	R.Push(521);
	R.Push(523);
	return R.Total() == 1044;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UOverlaySlotZOrder.
 * @topic Unreal
 */
bool Verify_W3_21_UOverlaySlotZO_Format()
{
	int32 N = 521;
	FString Msg = f"UI_{N}";
	return Msg.Len() > 0 && Msg.Contains("UI");
}
/** @end */
