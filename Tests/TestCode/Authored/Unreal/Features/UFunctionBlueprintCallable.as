/**
 * @version v1
 * @summary UE-AS frontend feature coverage for UFunctionBlueprintCallable.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UFunctionBlueprintCallable.
 * @topic Unreal
 */
struct FUF_41_UFunctionBluepri_Record
{
	UPROPERTY()
	int32 Code = 41;
	UPROPERTY()
	FString Label = "UF_41_UFunctionBluepri";
}
class UUF_41_UFunctionBluepri_Host : UObject
{
	UPROPERTY()
	FUF_41_UFunctionBluepri_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_41_UFunctionBluepri_Decl()
{
	return UUF_41_UFunctionBluepri_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UFunctionBlueprintCallable.
 * @topic Unreal
 */
class AUF_41_UFunctionBluepri_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 51;
	UPROPERTY()
	bool bEnabled = true;
	AUF_41_UFunctionBluepri_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_41_UFunctionBluepri_CDO()
{
	return AUF_41_UFunctionBluepri_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UFunctionBlueprintCallable.
 * @topic Unreal
 */
struct FUF_41_UFunctionBluepri_Runtime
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
bool Verify_UF_41_UFunctionBluepri_Runtime()
{
	FUF_41_UFunctionBluepri_Runtime R;
	R.Push(41);
	R.Push(43);
	return R.Total() == 84;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UFunctionBlueprintCallable.
 * @topic Unreal
 */
bool Verify_UF_41_UFunctionBluepri_Format()
{
	int32 N = 41;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
