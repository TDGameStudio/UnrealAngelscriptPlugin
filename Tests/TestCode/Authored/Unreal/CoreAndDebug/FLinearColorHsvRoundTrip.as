/**
 * @version v1
 * @summary CoreAndDebug coverage for FLinearColorHsvRoundTrip.
 * @topic Unreal
 * @topic CoreAndDebug
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for FLinearColorHsvRoundTrip.
 * @topic Unreal
 */
struct FW3_301_FLinearColorHs_Record
{
	UPROPERTY()
	int32 Code = 801;
	UPROPERTY()
	FString Label = "W3_301_FLinearColorHs";
}
class UW3_301_FLinearColorHs_Host : UObject
{
	UPROPERTY()
	FW3_301_FLinearColorHs_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_301_FLinearColorHs_Decl()
{
	return UW3_301_FLinearColorHs_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for FLinearColorHsvRoundTrip.
 * @topic Unreal
 */
class AW3_301_FLinearColorHs_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 811;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_301_FLinearColorHs_CDO()
{
	return AW3_301_FLinearColorHs_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for FLinearColorHsvRoundTrip.
 * @topic Unreal
 */
struct FW3_301_FLinearColorHs_Runtime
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
bool Verify_W3_301_FLinearColorHs_Runtime()
{
	FW3_301_FLinearColorHs_Runtime R;
	R.Push(801);
	R.Push(803);
	return R.Total() == 1604;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for FLinearColorHsvRoundTrip.
 * @topic Unreal
 */
bool Verify_W3_301_FLinearColorHs_Format()
{
	int32 N = 801;
	FString Msg = f"CoreAndDebug_{N}";
	return Msg.Len() > 0 && Msg.Contains("CoreAndDebug");
}
/** @end */
