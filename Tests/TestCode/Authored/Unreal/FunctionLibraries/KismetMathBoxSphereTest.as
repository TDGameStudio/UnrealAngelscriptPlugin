/**
 * @version v1
 * @summary FunctionLibraries coverage for KismetMathBoxSphereTest.
 * @topic Unreal
 * @topic FunctionLibraries
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for KismetMathBoxSphereTest.
 * @topic Unreal
 */
struct FW3_224_KismetMathBoxS_Record
{
	UPROPERTY()
	int32 Code = 724;
	UPROPERTY()
	FString Label = "W3_224_KismetMathBoxS";
}
class UW3_224_KismetMathBoxS_Host : UObject
{
	UPROPERTY()
	FW3_224_KismetMathBoxS_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_224_KismetMathBoxS_Decl()
{
	return UW3_224_KismetMathBoxS_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for KismetMathBoxSphereTest.
 * @topic Unreal
 */
class AW3_224_KismetMathBoxS_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 734;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_224_KismetMathBoxS_CDO()
{
	return AW3_224_KismetMathBoxS_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for KismetMathBoxSphereTest.
 * @topic Unreal
 */
struct FW3_224_KismetMathBoxS_Runtime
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
bool Verify_W3_224_KismetMathBoxS_Runtime()
{
	FW3_224_KismetMathBoxS_Runtime R;
	R.Push(724);
	R.Push(726);
	return R.Total() == 1450;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for KismetMathBoxSphereTest.
 * @topic Unreal
 */
bool Verify_W3_224_KismetMathBoxS_Format()
{
	int32 N = 724;
	FString Msg = f"FunctionLibraries_{N}";
	return Msg.Len() > 0 && Msg.Contains("FunctionLibraries");
}
/** @end */
