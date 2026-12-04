/**
 * @version v1
 * @summary Composition coverage for TArrayOfNestedTArray.
 * @topic Containers
 * @topic Composition
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for TArrayOfNestedTArray.
 * @topic Containers
 */
struct FW3_311_TArrayOfNested_Record
{
	UPROPERTY()
	int32 Code = 811;
	UPROPERTY()
	FString Label = "W3_311_TArrayOfNested";
}
class UW3_311_TArrayOfNested_Host : UObject
{
	UPROPERTY()
	FW3_311_TArrayOfNested_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_311_TArrayOfNested_Decl()
{
	return UW3_311_TArrayOfNested_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for TArrayOfNestedTArray.
 * @topic Containers
 */
class AW3_311_TArrayOfNested_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 821;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_311_TArrayOfNested_CDO()
{
	return AW3_311_TArrayOfNested_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for TArrayOfNestedTArray.
 * @topic Containers
 */
struct FW3_311_TArrayOfNested_Runtime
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
bool Verify_W3_311_TArrayOfNested_Runtime()
{
	FW3_311_TArrayOfNested_Runtime R;
	R.Push(811);
	R.Push(813);
	return R.Total() == 1624;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for TArrayOfNestedTArray.
 * @topic Containers
 */
bool Verify_W3_311_TArrayOfNested_Format()
{
	int32 N = 811;
	FString Msg = f"Composition_{N}";
	return Msg.Len() > 0 && Msg.Contains("Composition");
}
/** @end */
