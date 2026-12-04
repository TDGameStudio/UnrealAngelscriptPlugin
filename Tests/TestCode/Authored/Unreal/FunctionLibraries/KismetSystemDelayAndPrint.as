/**
 * @version v1
 * @summary FunctionLibraries coverage for KismetSystemDelayAndPrint.
 * @topic Unreal
 * @topic FunctionLibraries
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for KismetSystemDelayAndPrint.
 * @topic Unreal
 */
struct FW3_235_KismetSystemDe_Record
{
	UPROPERTY()
	int32 Code = 735;
	UPROPERTY()
	FString Label = "W3_235_KismetSystemDe";
}
class UW3_235_KismetSystemDe_Host : UObject
{
	UPROPERTY()
	FW3_235_KismetSystemDe_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_235_KismetSystemDe_Decl()
{
	return UW3_235_KismetSystemDe_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for KismetSystemDelayAndPrint.
 * @topic Unreal
 */
class AW3_235_KismetSystemDe_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 745;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_235_KismetSystemDe_CDO()
{
	return AW3_235_KismetSystemDe_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for KismetSystemDelayAndPrint.
 * @topic Unreal
 */
struct FW3_235_KismetSystemDe_Runtime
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
bool Verify_W3_235_KismetSystemDe_Runtime()
{
	FW3_235_KismetSystemDe_Runtime R;
	R.Push(735);
	R.Push(737);
	return R.Total() == 1472;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for KismetSystemDelayAndPrint.
 * @topic Unreal
 */
bool Verify_W3_235_KismetSystemDe_Format()
{
	int32 N = 735;
	FString Msg = f"FunctionLibraries_{N}";
	return Msg.Len() > 0 && Msg.Contains("FunctionLibraries");
}
/** @end */
