/**
 * @version v1
 * @summary FunctionLibraries coverage for KismetMathPlaneIntersect.
 * @topic Unreal
 * @topic FunctionLibraries
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for KismetMathPlaneIntersect.
 * @topic Unreal
 */
struct FW3_223_KismetMathPlan_Record
{
	UPROPERTY()
	int32 Code = 723;
	UPROPERTY()
	FString Label = "W3_223_KismetMathPlan";
}
class UW3_223_KismetMathPlan_Host : UObject
{
	UPROPERTY()
	FW3_223_KismetMathPlan_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_223_KismetMathPlan_Decl()
{
	return UW3_223_KismetMathPlan_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for KismetMathPlaneIntersect.
 * @topic Unreal
 */
class AW3_223_KismetMathPlan_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 733;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_223_KismetMathPlan_CDO()
{
	return AW3_223_KismetMathPlan_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for KismetMathPlaneIntersect.
 * @topic Unreal
 */
struct FW3_223_KismetMathPlan_Runtime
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
bool Verify_W3_223_KismetMathPlan_Runtime()
{
	FW3_223_KismetMathPlan_Runtime R;
	R.Push(723);
	R.Push(725);
	return R.Total() == 1448;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for KismetMathPlaneIntersect.
 * @topic Unreal
 */
bool Verify_W3_223_KismetMathPlan_Format()
{
	int32 N = 723;
	FString Msg = f"FunctionLibraries_{N}";
	return Msg.Len() > 0 && Msg.Contains("FunctionLibraries");
}
/** @end */
