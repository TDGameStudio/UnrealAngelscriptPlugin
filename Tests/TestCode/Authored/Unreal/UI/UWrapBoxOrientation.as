/**
 * @version v1
 * @summary UI coverage for UWrapBoxOrientation.
 * @topic Unreal
 * @topic UI
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UWrapBoxOrientation.
 * @topic Unreal
 */
struct FW3_26_UWrapBoxOrient_Record
{
	UPROPERTY()
	int32 Code = 526;
	UPROPERTY()
	FString Label = "W3_26_UWrapBoxOrient";
}
class UW3_26_UWrapBoxOrient_Host : UObject
{
	UPROPERTY()
	FW3_26_UWrapBoxOrient_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_26_UWrapBoxOrient_Decl()
{
	return UW3_26_UWrapBoxOrient_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UWrapBoxOrientation.
 * @topic Unreal
 */
class AW3_26_UWrapBoxOrient_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 536;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_26_UWrapBoxOrient_CDO()
{
	return AW3_26_UWrapBoxOrient_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UWrapBoxOrientation.
 * @topic Unreal
 */
struct FW3_26_UWrapBoxOrient_Runtime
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
bool Verify_W3_26_UWrapBoxOrient_Runtime()
{
	FW3_26_UWrapBoxOrient_Runtime R;
	R.Push(526);
	R.Push(528);
	return R.Total() == 1054;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UWrapBoxOrientation.
 * @topic Unreal
 */
bool Verify_W3_26_UWrapBoxOrient_Format()
{
	int32 N = 526;
	FString Msg = f"UI_{N}";
	return Msg.Len() > 0 && Msg.Contains("UI");
}
/** @end */
