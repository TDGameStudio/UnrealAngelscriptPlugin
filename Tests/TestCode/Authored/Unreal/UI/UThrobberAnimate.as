/**
 * @version v1
 * @summary UI coverage for UThrobberAnimate.
 * @topic Unreal
 * @topic UI
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UThrobberAnimate.
 * @topic Unreal
 */
struct FW3_13_UThrobberAnima_Record
{
	UPROPERTY()
	int32 Code = 513;
	UPROPERTY()
	FString Label = "W3_13_UThrobberAnima";
}
class UW3_13_UThrobberAnima_Host : UObject
{
	UPROPERTY()
	FW3_13_UThrobberAnima_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_13_UThrobberAnima_Decl()
{
	return UW3_13_UThrobberAnima_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UThrobberAnimate.
 * @topic Unreal
 */
class AW3_13_UThrobberAnima_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 523;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_13_UThrobberAnima_CDO()
{
	return AW3_13_UThrobberAnima_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UThrobberAnimate.
 * @topic Unreal
 */
struct FW3_13_UThrobberAnima_Runtime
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
bool Verify_W3_13_UThrobberAnima_Runtime()
{
	FW3_13_UThrobberAnima_Runtime R;
	R.Push(513);
	R.Push(515);
	return R.Total() == 1028;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UThrobberAnimate.
 * @topic Unreal
 */
bool Verify_W3_13_UThrobberAnima_Format()
{
	int32 N = 513;
	FString Msg = f"UI_{N}";
	return Msg.Len() > 0 && Msg.Contains("UI");
}
/** @end */
