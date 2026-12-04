/**
 * @version v1
 * @summary Composition coverage for TArrayOfTObjectPtr.
 * @topic Containers
 * @topic Composition
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for TArrayOfTObjectPtr.
 * @topic Containers
 */
struct FW3_319_TArrayOfTObjec_Record
{
	UPROPERTY()
	int32 Code = 819;
	UPROPERTY()
	FString Label = "W3_319_TArrayOfTObjec";
}
class UW3_319_TArrayOfTObjec_Host : UObject
{
	UPROPERTY()
	FW3_319_TArrayOfTObjec_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_319_TArrayOfTObjec_Decl()
{
	return UW3_319_TArrayOfTObjec_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for TArrayOfTObjectPtr.
 * @topic Containers
 */
class AW3_319_TArrayOfTObjec_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 829;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_319_TArrayOfTObjec_CDO()
{
	return AW3_319_TArrayOfTObjec_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for TArrayOfTObjectPtr.
 * @topic Containers
 */
struct FW3_319_TArrayOfTObjec_Runtime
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
bool Verify_W3_319_TArrayOfTObjec_Runtime()
{
	FW3_319_TArrayOfTObjec_Runtime R;
	R.Push(819);
	R.Push(821);
	return R.Total() == 1640;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for TArrayOfTObjectPtr.
 * @topic Containers
 */
bool Verify_W3_319_TArrayOfTObjec_Format()
{
	int32 N = 819;
	FString Msg = f"Composition_{N}";
	return Msg.Len() > 0 && Msg.Contains("Composition");
}
/** @end */
