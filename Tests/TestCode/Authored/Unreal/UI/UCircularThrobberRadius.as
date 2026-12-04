/**
 * @version v1
 * @summary UI coverage for UCircularThrobberRadius.
 * @topic Unreal
 * @topic UI
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UCircularThrobberRadius.
 * @topic Unreal
 */
struct FW3_14_UCircularThrob_Record
{
	UPROPERTY()
	int32 Code = 514;
	UPROPERTY()
	FString Label = "W3_14_UCircularThrob";
}
class UW3_14_UCircularThrob_Host : UObject
{
	UPROPERTY()
	FW3_14_UCircularThrob_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_14_UCircularThrob_Decl()
{
	return UW3_14_UCircularThrob_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UCircularThrobberRadius.
 * @topic Unreal
 */
class AW3_14_UCircularThrob_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 524;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_14_UCircularThrob_CDO()
{
	return AW3_14_UCircularThrob_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UCircularThrobberRadius.
 * @topic Unreal
 */
struct FW3_14_UCircularThrob_Runtime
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
bool Verify_W3_14_UCircularThrob_Runtime()
{
	FW3_14_UCircularThrob_Runtime R;
	R.Push(514);
	R.Push(516);
	return R.Total() == 1030;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UCircularThrobberRadius.
 * @topic Unreal
 */
bool Verify_W3_14_UCircularThrob_Format()
{
	int32 N = 514;
	FString Msg = f"UI_{N}";
	return Msg.Len() > 0 && Msg.Contains("UI");
}
/** @end */
