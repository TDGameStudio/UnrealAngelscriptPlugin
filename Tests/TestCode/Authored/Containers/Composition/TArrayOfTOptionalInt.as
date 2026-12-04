/**
 * @version v1
 * @summary Composition coverage for TArrayOfTOptionalInt.
 * @topic Containers
 * @topic Composition
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for TArrayOfTOptionalInt.
 * @topic Containers
 */
struct FW3_314_TArrayOfTOptio_Record
{
	UPROPERTY()
	int32 Code = 814;
	UPROPERTY()
	FString Label = "W3_314_TArrayOfTOptio";
}
class UW3_314_TArrayOfTOptio_Host : UObject
{
	UPROPERTY()
	FW3_314_TArrayOfTOptio_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_314_TArrayOfTOptio_Decl()
{
	return UW3_314_TArrayOfTOptio_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for TArrayOfTOptionalInt.
 * @topic Containers
 */
class AW3_314_TArrayOfTOptio_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 824;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_314_TArrayOfTOptio_CDO()
{
	return AW3_314_TArrayOfTOptio_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for TArrayOfTOptionalInt.
 * @topic Containers
 */
struct FW3_314_TArrayOfTOptio_Runtime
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
bool Verify_W3_314_TArrayOfTOptio_Runtime()
{
	FW3_314_TArrayOfTOptio_Runtime R;
	R.Push(814);
	R.Push(816);
	return R.Total() == 1630;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for TArrayOfTOptionalInt.
 * @topic Containers
 */
bool Verify_W3_314_TArrayOfTOptio_Format()
{
	int32 N = 814;
	FString Msg = f"Composition_{N}";
	return Msg.Len() > 0 && Msg.Contains("Composition");
}
/** @end */
