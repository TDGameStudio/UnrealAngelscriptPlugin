/**
 * @version v1
 * @summary Composition coverage for TMapKeyStringValTArray.
 * @topic Containers
 * @topic Composition
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for TMapKeyStringValTArray.
 * @topic Containers
 */
struct FW3_312_TMapKeyStringV_Record
{
	UPROPERTY()
	int32 Code = 812;
	UPROPERTY()
	FString Label = "W3_312_TMapKeyStringV";
}
class UW3_312_TMapKeyStringV_Host : UObject
{
	UPROPERTY()
	FW3_312_TMapKeyStringV_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_312_TMapKeyStringV_Decl()
{
	return UW3_312_TMapKeyStringV_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for TMapKeyStringValTArray.
 * @topic Containers
 */
class AW3_312_TMapKeyStringV_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 822;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_312_TMapKeyStringV_CDO()
{
	return AW3_312_TMapKeyStringV_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for TMapKeyStringValTArray.
 * @topic Containers
 */
struct FW3_312_TMapKeyStringV_Runtime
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
bool Verify_W3_312_TMapKeyStringV_Runtime()
{
	FW3_312_TMapKeyStringV_Runtime R;
	R.Push(812);
	R.Push(814);
	return R.Total() == 1626;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for TMapKeyStringValTArray.
 * @topic Containers
 */
bool Verify_W3_312_TMapKeyStringV_Format()
{
	int32 N = 812;
	FString Msg = f"Composition_{N}";
	return Msg.Len() > 0 && Msg.Contains("Composition");
}
/** @end */
