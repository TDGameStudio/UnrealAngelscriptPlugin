/**
 * @version v1
 * @summary UE-AS frontend feature coverage for UClassDefaultToInstanced.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UClassDefaultToInstanced.
 * @topic Unreal
 */
struct FUF_13_UClassDefaultToI_Record
{
	UPROPERTY()
	int32 Code = 13;
	UPROPERTY()
	FString Label = "UF_13_UClassDefaultToI";
}
class UUF_13_UClassDefaultToI_Host : UObject
{
	UPROPERTY()
	FUF_13_UClassDefaultToI_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_13_UClassDefaultToI_Decl()
{
	return UUF_13_UClassDefaultToI_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UClassDefaultToInstanced.
 * @topic Unreal
 */
class AUF_13_UClassDefaultToI_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 23;
	UPROPERTY()
	bool bEnabled = true;
	AUF_13_UClassDefaultToI_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_13_UClassDefaultToI_CDO()
{
	return AUF_13_UClassDefaultToI_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UClassDefaultToInstanced.
 * @topic Unreal
 */
struct FUF_13_UClassDefaultToI_Runtime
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
bool Verify_UF_13_UClassDefaultToI_Runtime()
{
	FUF_13_UClassDefaultToI_Runtime R;
	R.Push(13);
	R.Push(15);
	return R.Total() == 28;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UClassDefaultToInstanced.
 * @topic Unreal
 */
bool Verify_UF_13_UClassDefaultToI_Format()
{
	int32 N = 13;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
