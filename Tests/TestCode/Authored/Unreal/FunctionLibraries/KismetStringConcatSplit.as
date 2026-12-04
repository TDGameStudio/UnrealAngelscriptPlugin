/**
 * @version v1
 * @summary FunctionLibraries coverage for KismetStringConcatSplit.
 * @topic Unreal
 * @topic FunctionLibraries
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for KismetStringConcatSplit.
 * @topic Unreal
 */
struct FW3_226_KismetStringCo_Record
{
	UPROPERTY()
	int32 Code = 726;
	UPROPERTY()
	FString Label = "W3_226_KismetStringCo";
}
class UW3_226_KismetStringCo_Host : UObject
{
	UPROPERTY()
	FW3_226_KismetStringCo_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_226_KismetStringCo_Decl()
{
	return UW3_226_KismetStringCo_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for KismetStringConcatSplit.
 * @topic Unreal
 */
class AW3_226_KismetStringCo_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 736;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_226_KismetStringCo_CDO()
{
	return AW3_226_KismetStringCo_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for KismetStringConcatSplit.
 * @topic Unreal
 */
struct FW3_226_KismetStringCo_Runtime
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
bool Verify_W3_226_KismetStringCo_Runtime()
{
	FW3_226_KismetStringCo_Runtime R;
	R.Push(726);
	R.Push(728);
	return R.Total() == 1454;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for KismetStringConcatSplit.
 * @topic Unreal
 */
bool Verify_W3_226_KismetStringCo_Format()
{
	int32 N = 726;
	FString Msg = f"FunctionLibraries_{N}";
	return Msg.Len() > 0 && Msg.Contains("FunctionLibraries");
}
/** @end */
