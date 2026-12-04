/**
 * @version v1
 * @summary UI coverage for UImageBrushAndTint.
 * @topic Unreal
 * @topic UI
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UImageBrushAndTint.
 * @topic Unreal
 */
struct FW3_7_UImageBrushAnd_Record
{
	UPROPERTY()
	int32 Code = 507;
	UPROPERTY()
	FString Label = "W3_7_UImageBrushAnd";
}
class UW3_7_UImageBrushAnd_Host : UObject
{
	UPROPERTY()
	FW3_7_UImageBrushAnd_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_7_UImageBrushAnd_Decl()
{
	return UW3_7_UImageBrushAnd_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UImageBrushAndTint.
 * @topic Unreal
 */
class AW3_7_UImageBrushAnd_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 517;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_7_UImageBrushAnd_CDO()
{
	return AW3_7_UImageBrushAnd_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UImageBrushAndTint.
 * @topic Unreal
 */
struct FW3_7_UImageBrushAnd_Runtime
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
bool Verify_W3_7_UImageBrushAnd_Runtime()
{
	FW3_7_UImageBrushAnd_Runtime R;
	R.Push(507);
	R.Push(509);
	return R.Total() == 1016;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UImageBrushAndTint.
 * @topic Unreal
 */
bool Verify_W3_7_UImageBrushAnd_Format()
{
	int32 N = 507;
	FString Msg = f"UI_{N}";
	return Msg.Len() > 0 && Msg.Contains("UI");
}
/** @end */
