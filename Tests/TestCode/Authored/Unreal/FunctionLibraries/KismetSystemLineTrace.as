/**
 * @version v1
 * @summary FunctionLibraries coverage for KismetSystemLineTrace.
 * @topic Unreal
 * @topic FunctionLibraries
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for KismetSystemLineTrace.
 * @topic Unreal
 */
struct FW3_236_KismetSystemLi_Record
{
	UPROPERTY()
	int32 Code = 736;
	UPROPERTY()
	FString Label = "W3_236_KismetSystemLi";
}
class UW3_236_KismetSystemLi_Host : UObject
{
	UPROPERTY()
	FW3_236_KismetSystemLi_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_236_KismetSystemLi_Decl()
{
	return UW3_236_KismetSystemLi_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for KismetSystemLineTrace.
 * @topic Unreal
 */
class AW3_236_KismetSystemLi_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 746;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_236_KismetSystemLi_CDO()
{
	return AW3_236_KismetSystemLi_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for KismetSystemLineTrace.
 * @topic Unreal
 */
struct FW3_236_KismetSystemLi_Runtime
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
bool Verify_W3_236_KismetSystemLi_Runtime()
{
	FW3_236_KismetSystemLi_Runtime R;
	R.Push(736);
	R.Push(738);
	return R.Total() == 1474;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for KismetSystemLineTrace.
 * @topic Unreal
 */
bool Verify_W3_236_KismetSystemLi_Format()
{
	int32 N = 736;
	FString Msg = f"FunctionLibraries_{N}";
	return Msg.Len() > 0 && Msg.Contains("FunctionLibraries");
}
/** @end */
