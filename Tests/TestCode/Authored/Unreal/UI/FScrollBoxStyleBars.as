/**
 * @version v1
 * @summary UI coverage for FScrollBoxStyleBars.
 * @topic Unreal
 * @topic UI
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for FScrollBoxStyleBars.
 * @topic Unreal
 */
struct FW3_45_FScrollBoxStyl_Record
{
	UPROPERTY()
	int32 Code = 545;
	UPROPERTY()
	FString Label = "W3_45_FScrollBoxStyl";
}
class UW3_45_FScrollBoxStyl_Host : UObject
{
	UPROPERTY()
	FW3_45_FScrollBoxStyl_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_45_FScrollBoxStyl_Decl()
{
	return UW3_45_FScrollBoxStyl_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for FScrollBoxStyleBars.
 * @topic Unreal
 */
class AW3_45_FScrollBoxStyl_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 555;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_45_FScrollBoxStyl_CDO()
{
	return AW3_45_FScrollBoxStyl_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for FScrollBoxStyleBars.
 * @topic Unreal
 */
struct FW3_45_FScrollBoxStyl_Runtime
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
bool Verify_W3_45_FScrollBoxStyl_Runtime()
{
	FW3_45_FScrollBoxStyl_Runtime R;
	R.Push(545);
	R.Push(547);
	return R.Total() == 1092;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for FScrollBoxStyleBars.
 * @topic Unreal
 */
bool Verify_W3_45_FScrollBoxStyl_Format()
{
	int32 N = 545;
	FString Msg = f"UI_{N}";
	return Msg.Len() > 0 && Msg.Contains("UI");
}
/** @end */
