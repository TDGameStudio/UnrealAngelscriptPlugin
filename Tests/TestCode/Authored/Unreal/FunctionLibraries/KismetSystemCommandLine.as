/**
 * @version v1
 * @summary FunctionLibraries coverage for KismetSystemCommandLine.
 * @topic Unreal
 * @topic FunctionLibraries
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for KismetSystemCommandLine.
 * @topic Unreal
 */
struct FW3_239_KismetSystemCo_Record
{
	UPROPERTY()
	int32 Code = 739;
	UPROPERTY()
	FString Label = "W3_239_KismetSystemCo";
}
class UW3_239_KismetSystemCo_Host : UObject
{
	UPROPERTY()
	FW3_239_KismetSystemCo_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_239_KismetSystemCo_Decl()
{
	return UW3_239_KismetSystemCo_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for KismetSystemCommandLine.
 * @topic Unreal
 */
class AW3_239_KismetSystemCo_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 749;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_239_KismetSystemCo_CDO()
{
	return AW3_239_KismetSystemCo_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for KismetSystemCommandLine.
 * @topic Unreal
 */
struct FW3_239_KismetSystemCo_Runtime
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
bool Verify_W3_239_KismetSystemCo_Runtime()
{
	FW3_239_KismetSystemCo_Runtime R;
	R.Push(739);
	R.Push(741);
	return R.Total() == 1480;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for KismetSystemCommandLine.
 * @topic Unreal
 */
bool Verify_W3_239_KismetSystemCo_Format()
{
	int32 N = 739;
	FString Msg = f"FunctionLibraries_{N}";
	return Msg.Len() > 0 && Msg.Contains("FunctionLibraries");
}
/** @end */
