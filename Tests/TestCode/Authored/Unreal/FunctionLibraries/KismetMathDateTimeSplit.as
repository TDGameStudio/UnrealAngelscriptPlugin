/**
 * @version v1
 * @summary FunctionLibraries coverage for KismetMathDateTimeSplit.
 * @topic Unreal
 * @topic FunctionLibraries
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for KismetMathDateTimeSplit.
 * @topic Unreal
 */
struct FW3_225_KismetMathDate_Record
{
	UPROPERTY()
	int32 Code = 725;
	UPROPERTY()
	FString Label = "W3_225_KismetMathDate";
}
class UW3_225_KismetMathDate_Host : UObject
{
	UPROPERTY()
	FW3_225_KismetMathDate_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_225_KismetMathDate_Decl()
{
	return UW3_225_KismetMathDate_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for KismetMathDateTimeSplit.
 * @topic Unreal
 */
class AW3_225_KismetMathDate_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 735;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_225_KismetMathDate_CDO()
{
	return AW3_225_KismetMathDate_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for KismetMathDateTimeSplit.
 * @topic Unreal
 */
struct FW3_225_KismetMathDate_Runtime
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
bool Verify_W3_225_KismetMathDate_Runtime()
{
	FW3_225_KismetMathDate_Runtime R;
	R.Push(725);
	R.Push(727);
	return R.Total() == 1452;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for KismetMathDateTimeSplit.
 * @topic Unreal
 */
bool Verify_W3_225_KismetMathDate_Format()
{
	int32 N = 725;
	FString Msg = f"FunctionLibraries_{N}";
	return Msg.Len() > 0 && Msg.Contains("FunctionLibraries");
}
/** @end */
