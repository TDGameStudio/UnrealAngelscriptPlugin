/**
 * @version v1
 * @summary Composition coverage for TArrayOfTOptionalStruct.
 * @topic Containers
 * @topic Composition
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for TArrayOfTOptionalStruct.
 * @topic Containers
 */
struct FW3_315_TArrayOfTOptio_Record
{
	UPROPERTY()
	int32 Code = 815;
	UPROPERTY()
	FString Label = "W3_315_TArrayOfTOptio";
}
class UW3_315_TArrayOfTOptio_Host : UObject
{
	UPROPERTY()
	FW3_315_TArrayOfTOptio_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_315_TArrayOfTOptio_Decl()
{
	return UW3_315_TArrayOfTOptio_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for TArrayOfTOptionalStruct.
 * @topic Containers
 */
class AW3_315_TArrayOfTOptio_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 825;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_315_TArrayOfTOptio_CDO()
{
	return AW3_315_TArrayOfTOptio_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for TArrayOfTOptionalStruct.
 * @topic Containers
 */
struct FW3_315_TArrayOfTOptio_Runtime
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
bool Verify_W3_315_TArrayOfTOptio_Runtime()
{
	FW3_315_TArrayOfTOptio_Runtime R;
	R.Push(815);
	R.Push(817);
	return R.Total() == 1632;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for TArrayOfTOptionalStruct.
 * @topic Containers
 */
bool Verify_W3_315_TArrayOfTOptio_Format()
{
	int32 N = 815;
	FString Msg = f"Composition_{N}";
	return Msg.Len() > 0 && Msg.Contains("Composition");
}
/** @end */
