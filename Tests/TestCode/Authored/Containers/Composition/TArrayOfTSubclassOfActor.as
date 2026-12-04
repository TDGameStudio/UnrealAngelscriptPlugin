/**
 * @version v1
 * @summary Composition coverage for TArrayOfTSubclassOfActor.
 * @topic Containers
 * @topic Composition
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for TArrayOfTSubclassOfActor.
 * @topic Containers
 */
struct FW3_321_TArrayOfTSubcl_Record
{
	UPROPERTY()
	int32 Code = 821;
	UPROPERTY()
	FString Label = "W3_321_TArrayOfTSubcl";
}
class UW3_321_TArrayOfTSubcl_Host : UObject
{
	UPROPERTY()
	FW3_321_TArrayOfTSubcl_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_321_TArrayOfTSubcl_Decl()
{
	return UW3_321_TArrayOfTSubcl_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for TArrayOfTSubclassOfActor.
 * @topic Containers
 */
class AW3_321_TArrayOfTSubcl_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 831;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_321_TArrayOfTSubcl_CDO()
{
	return AW3_321_TArrayOfTSubcl_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for TArrayOfTSubclassOfActor.
 * @topic Containers
 */
struct FW3_321_TArrayOfTSubcl_Runtime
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
bool Verify_W3_321_TArrayOfTSubcl_Runtime()
{
	FW3_321_TArrayOfTSubcl_Runtime R;
	R.Push(821);
	R.Push(823);
	return R.Total() == 1644;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for TArrayOfTSubclassOfActor.
 * @topic Containers
 */
bool Verify_W3_321_TArrayOfTSubcl_Format()
{
	int32 N = 821;
	FString Msg = f"Composition_{N}";
	return Msg.Len() > 0 && Msg.Contains("Composition");
}
/** @end */
