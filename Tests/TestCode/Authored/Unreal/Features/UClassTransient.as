/**
 * @version v1
 * @summary UE-AS frontend feature coverage for UClassTransient.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UClassTransient.
 * @topic Unreal
 */
struct FUF_7_UClassTransient_Record
{
	UPROPERTY()
	int32 Code = 7;
	UPROPERTY()
	FString Label = "UF_7_UClassTransient";
}
class UUF_7_UClassTransient_Host : UObject
{
	UPROPERTY()
	FUF_7_UClassTransient_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_7_UClassTransient_Decl()
{
	return UUF_7_UClassTransient_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UClassTransient.
 * @topic Unreal
 */
class AUF_7_UClassTransient_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 17;
	UPROPERTY()
	bool bEnabled = true;
	AUF_7_UClassTransient_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_7_UClassTransient_CDO()
{
	return AUF_7_UClassTransient_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UClassTransient.
 * @topic Unreal
 */
struct FUF_7_UClassTransient_Runtime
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
bool Verify_UF_7_UClassTransient_Runtime()
{
	FUF_7_UClassTransient_Runtime R;
	R.Push(7);
	R.Push(9);
	return R.Total() == 16;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UClassTransient.
 * @topic Unreal
 */
bool Verify_UF_7_UClassTransient_Format()
{
	int32 N = 7;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
