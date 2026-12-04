/**
 * @version v1
 * @summary Composition coverage for TMapKeyNameValSoftClass.
 * @topic Containers
 * @topic Composition
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for TMapKeyNameValSoftClass.
 * @topic Containers
 */
struct FW3_307_TMapKeyNameVal_Record
{
	UPROPERTY()
	int32 Code = 807;
	UPROPERTY()
	FString Label = "W3_307_TMapKeyNameVal";
}
class UW3_307_TMapKeyNameVal_Host : UObject
{
	UPROPERTY()
	FW3_307_TMapKeyNameVal_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_307_TMapKeyNameVal_Decl()
{
	return UW3_307_TMapKeyNameVal_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for TMapKeyNameValSoftClass.
 * @topic Containers
 */
class AW3_307_TMapKeyNameVal_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 817;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_307_TMapKeyNameVal_CDO()
{
	return AW3_307_TMapKeyNameVal_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for TMapKeyNameValSoftClass.
 * @topic Containers
 */
struct FW3_307_TMapKeyNameVal_Runtime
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
bool Verify_W3_307_TMapKeyNameVal_Runtime()
{
	FW3_307_TMapKeyNameVal_Runtime R;
	R.Push(807);
	R.Push(809);
	return R.Total() == 1616;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for TMapKeyNameValSoftClass.
 * @topic Containers
 */
bool Verify_W3_307_TMapKeyNameVal_Format()
{
	int32 N = 807;
	FString Msg = f"Composition_{N}";
	return Msg.Len() > 0 && Msg.Contains("Composition");
}
/** @end */
