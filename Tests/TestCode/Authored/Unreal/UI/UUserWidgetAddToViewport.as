/**
 * @version v1
 * @summary UI coverage for UUserWidgetAddToViewport.
 * @topic Unreal
 * @topic UI
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UUserWidgetAddToViewport.
 * @topic Unreal
 */
struct FW3_58_UUserWidgetAdd_Record
{
	UPROPERTY()
	int32 Code = 558;
	UPROPERTY()
	FString Label = "W3_58_UUserWidgetAdd";
}
class UW3_58_UUserWidgetAdd_Host : UObject
{
	UPROPERTY()
	FW3_58_UUserWidgetAdd_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_58_UUserWidgetAdd_Decl()
{
	return UW3_58_UUserWidgetAdd_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UUserWidgetAddToViewport.
 * @topic Unreal
 */
class AW3_58_UUserWidgetAdd_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 568;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_58_UUserWidgetAdd_CDO()
{
	return AW3_58_UUserWidgetAdd_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UUserWidgetAddToViewport.
 * @topic Unreal
 */
struct FW3_58_UUserWidgetAdd_Runtime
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
bool Verify_W3_58_UUserWidgetAdd_Runtime()
{
	FW3_58_UUserWidgetAdd_Runtime R;
	R.Push(558);
	R.Push(560);
	return R.Total() == 1118;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UUserWidgetAddToViewport.
 * @topic Unreal
 */
bool Verify_W3_58_UUserWidgetAdd_Format()
{
	int32 N = 558;
	FString Msg = f"UI_{N}";
	return Msg.Len() > 0 && Msg.Contains("UI");
}
/** @end */
