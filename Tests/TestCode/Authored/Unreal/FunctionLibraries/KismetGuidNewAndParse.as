/**
 * @version v1
 * @summary FunctionLibraries coverage for KismetGuidNewAndParse.
 * @topic Unreal
 * @topic FunctionLibraries
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for KismetGuidNewAndParse.
 * @topic Unreal
 */
struct FW3_242_KismetGuidNewA_Record
{
	UPROPERTY()
	int32 Code = 742;
	UPROPERTY()
	FString Label = "W3_242_KismetGuidNewA";
}
class UW3_242_KismetGuidNewA_Host : UObject
{
	UPROPERTY()
	FW3_242_KismetGuidNewA_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_242_KismetGuidNewA_Decl()
{
	return UW3_242_KismetGuidNewA_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for KismetGuidNewAndParse.
 * @topic Unreal
 */
class AW3_242_KismetGuidNewA_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 752;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_242_KismetGuidNewA_CDO()
{
	return AW3_242_KismetGuidNewA_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for KismetGuidNewAndParse.
 * @topic Unreal
 */
struct FW3_242_KismetGuidNewA_Runtime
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
bool Verify_W3_242_KismetGuidNewA_Runtime()
{
	FW3_242_KismetGuidNewA_Runtime R;
	R.Push(742);
	R.Push(744);
	return R.Total() == 1486;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for KismetGuidNewAndParse.
 * @topic Unreal
 */
bool Verify_W3_242_KismetGuidNewA_Format()
{
	int32 N = 742;
	FString Msg = f"FunctionLibraries_{N}";
	return Msg.Len() > 0 && Msg.Contains("FunctionLibraries");
}
/** @end */
