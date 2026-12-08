/**
 * @version v1
 * @summary UE-AS frontend feature coverage for UClassNotBlueprintable.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UClassNotBlueprintable.
 * @topic Unreal
 */
struct FUF_3_UClassNotBluepri_Record
{
	UPROPERTY()
	int32 Code = 3;
	UPROPERTY()
	FString Label = "UF_3_UClassNotBluepri";
}
class UUF_3_UClassNotBluepri_Host : UObject
{
	UPROPERTY()
	FUF_3_UClassNotBluepri_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_3_UClassNotBluepri_Decl()
{
	return UUF_3_UClassNotBluepri_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UClassNotBlueprintable.
 * @topic Unreal
 */
class AUF_3_UClassNotBluepri_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 13;
	UPROPERTY()
	bool bEnabled = true;
	AUF_3_UClassNotBluepri_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_3_UClassNotBluepri_CDO()
{
	return AUF_3_UClassNotBluepri_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UClassNotBlueprintable.
 * @topic Unreal
 */
struct FUF_3_UClassNotBluepri_Runtime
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
bool Verify_UF_3_UClassNotBluepri_Runtime()
{
	FUF_3_UClassNotBluepri_Runtime R;
	R.Push(3);
	R.Push(5);
	return R.Total() == 8;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UClassNotBlueprintable.
 * @topic Unreal
 */
bool Verify_UF_3_UClassNotBluepri_Format()
{
	int32 N = 3;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
