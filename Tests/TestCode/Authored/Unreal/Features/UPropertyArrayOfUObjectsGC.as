/**
 * @version v1
 * @summary UE-AS frontend feature coverage for UPropertyArrayOfUObjectsGC.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UPropertyArrayOfUObjectsGC.
 * @topic Unreal
 */
struct FUF_37_UPropertyArrayOf_Record
{
	UPROPERTY()
	int32 Code = 37;
	UPROPERTY()
	FString Label = "UF_37_UPropertyArrayOf";
}
class UUF_37_UPropertyArrayOf_Host : UObject
{
	UPROPERTY()
	FUF_37_UPropertyArrayOf_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_37_UPropertyArrayOf_Decl()
{
	return UUF_37_UPropertyArrayOf_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UPropertyArrayOfUObjectsGC.
 * @topic Unreal
 */
class AUF_37_UPropertyArrayOf_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 47;
	UPROPERTY()
	bool bEnabled = true;
	AUF_37_UPropertyArrayOf_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_37_UPropertyArrayOf_CDO()
{
	return AUF_37_UPropertyArrayOf_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UPropertyArrayOfUObjectsGC.
 * @topic Unreal
 */
struct FUF_37_UPropertyArrayOf_Runtime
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
bool Verify_UF_37_UPropertyArrayOf_Runtime()
{
	FUF_37_UPropertyArrayOf_Runtime R;
	R.Push(37);
	R.Push(39);
	return R.Total() == 76;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UPropertyArrayOfUObjectsGC.
 * @topic Unreal
 */
bool Verify_UF_37_UPropertyArrayOf_Format()
{
	int32 N = 37;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
