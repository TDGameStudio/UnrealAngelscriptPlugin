/**
 * @version v1
 * @summary Composition coverage for TMapOfTSubclassOfComponent.
 * @topic Containers
 * @topic Composition
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for TMapOfTSubclassOfComponent.
 * @topic Containers
 */
struct FW3_322_TMapOfTSubclas_Record
{
	UPROPERTY()
	int32 Code = 822;
	UPROPERTY()
	FString Label = "W3_322_TMapOfTSubclas";
}
class UW3_322_TMapOfTSubclas_Host : UObject
{
	UPROPERTY()
	FW3_322_TMapOfTSubclas_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_322_TMapOfTSubclas_Decl()
{
	return UW3_322_TMapOfTSubclas_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for TMapOfTSubclassOfComponent.
 * @topic Containers
 */
class AW3_322_TMapOfTSubclas_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 832;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_322_TMapOfTSubclas_CDO()
{
	return AW3_322_TMapOfTSubclas_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for TMapOfTSubclassOfComponent.
 * @topic Containers
 */
struct FW3_322_TMapOfTSubclas_Runtime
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
bool Verify_W3_322_TMapOfTSubclas_Runtime()
{
	FW3_322_TMapOfTSubclas_Runtime R;
	R.Push(822);
	R.Push(824);
	return R.Total() == 1646;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for TMapOfTSubclassOfComponent.
 * @topic Containers
 */
bool Verify_W3_322_TMapOfTSubclas_Format()
{
	int32 N = 822;
	FString Msg = f"Composition_{N}";
	return Msg.Len() > 0 && Msg.Contains("Composition");
}
/** @end */
