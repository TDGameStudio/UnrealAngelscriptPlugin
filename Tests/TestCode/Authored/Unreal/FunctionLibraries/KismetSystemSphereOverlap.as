/**
 * @version v1
 * @summary FunctionLibraries coverage for KismetSystemSphereOverlap.
 * @topic Unreal
 * @topic FunctionLibraries
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for KismetSystemSphereOverlap.
 * @topic Unreal
 */
struct FW3_237_KismetSystemSp_Record
{
	UPROPERTY()
	int32 Code = 737;
	UPROPERTY()
	FString Label = "W3_237_KismetSystemSp";
}
class UW3_237_KismetSystemSp_Host : UObject
{
	UPROPERTY()
	FW3_237_KismetSystemSp_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_237_KismetSystemSp_Decl()
{
	return UW3_237_KismetSystemSp_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for KismetSystemSphereOverlap.
 * @topic Unreal
 */
class AW3_237_KismetSystemSp_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 747;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_237_KismetSystemSp_CDO()
{
	return AW3_237_KismetSystemSp_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for KismetSystemSphereOverlap.
 * @topic Unreal
 */
struct FW3_237_KismetSystemSp_Runtime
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
bool Verify_W3_237_KismetSystemSp_Runtime()
{
	FW3_237_KismetSystemSp_Runtime R;
	R.Push(737);
	R.Push(739);
	return R.Total() == 1476;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for KismetSystemSphereOverlap.
 * @topic Unreal
 */
bool Verify_W3_237_KismetSystemSp_Format()
{
	int32 N = 737;
	FString Msg = f"FunctionLibraries_{N}";
	return Msg.Len() > 0 && Msg.Contains("FunctionLibraries");
}
/** @end */
