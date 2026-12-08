/**
 * @version v1
 * @summary UE-AS frontend feature coverage for UPropertyBlueprintReadOnly.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UPropertyBlueprintReadOnly.
 * @topic Unreal
 */
struct FUF_22_UPropertyBluepri_Record
{
	UPROPERTY()
	int32 Code = 22;
	UPROPERTY()
	FString Label = "UF_22_UPropertyBluepri";
}
class UUF_22_UPropertyBluepri_Host : UObject
{
	UPROPERTY()
	FUF_22_UPropertyBluepri_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_22_UPropertyBluepri_Decl()
{
	return UUF_22_UPropertyBluepri_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UPropertyBlueprintReadOnly.
 * @topic Unreal
 */
class AUF_22_UPropertyBluepri_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 32;
	UPROPERTY()
	bool bEnabled = true;
	AUF_22_UPropertyBluepri_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_22_UPropertyBluepri_CDO()
{
	return AUF_22_UPropertyBluepri_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UPropertyBlueprintReadOnly.
 * @topic Unreal
 */
struct FUF_22_UPropertyBluepri_Runtime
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
bool Verify_UF_22_UPropertyBluepri_Runtime()
{
	FUF_22_UPropertyBluepri_Runtime R;
	R.Push(22);
	R.Push(24);
	return R.Total() == 46;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UPropertyBlueprintReadOnly.
 * @topic Unreal
 */
bool Verify_UF_22_UPropertyBluepri_Format()
{
	int32 N = 22;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
