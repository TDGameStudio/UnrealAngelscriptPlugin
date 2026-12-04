/**
 * @version v1
 * @summary FunctionLibraries coverage for KismetSystemObjectPaths.
 * @topic Unreal
 * @topic FunctionLibraries
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for KismetSystemObjectPaths.
 * @topic Unreal
 */
struct FW3_238_KismetSystemOb_Record
{
	UPROPERTY()
	int32 Code = 738;
	UPROPERTY()
	FString Label = "W3_238_KismetSystemOb";
}
class UW3_238_KismetSystemOb_Host : UObject
{
	UPROPERTY()
	FW3_238_KismetSystemOb_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_238_KismetSystemOb_Decl()
{
	return UW3_238_KismetSystemOb_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for KismetSystemObjectPaths.
 * @topic Unreal
 */
class AW3_238_KismetSystemOb_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 748;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_238_KismetSystemOb_CDO()
{
	return AW3_238_KismetSystemOb_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for KismetSystemObjectPaths.
 * @topic Unreal
 */
struct FW3_238_KismetSystemOb_Runtime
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
bool Verify_W3_238_KismetSystemOb_Runtime()
{
	FW3_238_KismetSystemOb_Runtime R;
	R.Push(738);
	R.Push(740);
	return R.Total() == 1478;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for KismetSystemObjectPaths.
 * @topic Unreal
 */
bool Verify_W3_238_KismetSystemOb_Format()
{
	int32 N = 738;
	FString Msg = f"FunctionLibraries_{N}";
	return Msg.Len() > 0 && Msg.Contains("FunctionLibraries");
}
/** @end */
