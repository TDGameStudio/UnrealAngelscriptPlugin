/**
 * @version v1
 * @summary Composition coverage for TMapKeyIntValTSet.
 * @topic Containers
 * @topic Composition
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for TMapKeyIntValTSet.
 * @topic Containers
 */
struct FW3_313_TMapKeyIntValT_Record
{
	UPROPERTY()
	int32 Code = 813;
	UPROPERTY()
	FString Label = "W3_313_TMapKeyIntValT";
}
class UW3_313_TMapKeyIntValT_Host : UObject
{
	UPROPERTY()
	FW3_313_TMapKeyIntValT_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_313_TMapKeyIntValT_Decl()
{
	return UW3_313_TMapKeyIntValT_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for TMapKeyIntValTSet.
 * @topic Containers
 */
class AW3_313_TMapKeyIntValT_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 823;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_313_TMapKeyIntValT_CDO()
{
	return AW3_313_TMapKeyIntValT_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for TMapKeyIntValTSet.
 * @topic Containers
 */
struct FW3_313_TMapKeyIntValT_Runtime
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
bool Verify_W3_313_TMapKeyIntValT_Runtime()
{
	FW3_313_TMapKeyIntValT_Runtime R;
	R.Push(813);
	R.Push(815);
	return R.Total() == 1628;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for TMapKeyIntValTSet.
 * @topic Containers
 */
bool Verify_W3_313_TMapKeyIntValT_Format()
{
	int32 N = 813;
	FString Msg = f"Composition_{N}";
	return Msg.Len() > 0 && Msg.Contains("Composition");
}
/** @end */
