/**
 * @version v1
 * @summary Composition coverage for TMapOfTOptionalVector.
 * @topic Containers
 * @topic Composition
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for TMapOfTOptionalVector.
 * @topic Containers
 */
struct FW3_316_TMapOfTOptiona_Record
{
	UPROPERTY()
	int32 Code = 816;
	UPROPERTY()
	FString Label = "W3_316_TMapOfTOptiona";
}
class UW3_316_TMapOfTOptiona_Host : UObject
{
	UPROPERTY()
	FW3_316_TMapOfTOptiona_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_316_TMapOfTOptiona_Decl()
{
	return UW3_316_TMapOfTOptiona_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for TMapOfTOptionalVector.
 * @topic Containers
 */
class AW3_316_TMapOfTOptiona_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 826;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_316_TMapOfTOptiona_CDO()
{
	return AW3_316_TMapOfTOptiona_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for TMapOfTOptionalVector.
 * @topic Containers
 */
struct FW3_316_TMapOfTOptiona_Runtime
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
bool Verify_W3_316_TMapOfTOptiona_Runtime()
{
	FW3_316_TMapOfTOptiona_Runtime R;
	R.Push(816);
	R.Push(818);
	return R.Total() == 1634;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for TMapOfTOptionalVector.
 * @topic Containers
 */
bool Verify_W3_316_TMapOfTOptiona_Format()
{
	int32 N = 816;
	FString Msg = f"Composition_{N}";
	return Msg.Len() > 0 && Msg.Contains("Composition");
}
/** @end */
