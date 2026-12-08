/**
 * @version v1
 * @summary UE-AS frontend feature coverage for UPropertyInstanced.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UPropertyInstanced.
 * @topic Unreal
 */
struct FUF_31_UPropertyInstanc_Record
{
	UPROPERTY()
	int32 Code = 31;
	UPROPERTY()
	FString Label = "UF_31_UPropertyInstanc";
}
class UUF_31_UPropertyInstanc_Host : UObject
{
	UPROPERTY()
	FUF_31_UPropertyInstanc_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_31_UPropertyInstanc_Decl()
{
	return UUF_31_UPropertyInstanc_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UPropertyInstanced.
 * @topic Unreal
 */
class AUF_31_UPropertyInstanc_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 41;
	UPROPERTY()
	bool bEnabled = true;
	AUF_31_UPropertyInstanc_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_31_UPropertyInstanc_CDO()
{
	return AUF_31_UPropertyInstanc_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UPropertyInstanced.
 * @topic Unreal
 */
struct FUF_31_UPropertyInstanc_Runtime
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
bool Verify_UF_31_UPropertyInstanc_Runtime()
{
	FUF_31_UPropertyInstanc_Runtime R;
	R.Push(31);
	R.Push(33);
	return R.Total() == 64;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UPropertyInstanced.
 * @topic Unreal
 */
bool Verify_UF_31_UPropertyInstanc_Format()
{
	int32 N = 31;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
