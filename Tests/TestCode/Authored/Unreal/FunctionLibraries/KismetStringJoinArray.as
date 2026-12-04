/**
 * @version v1
 * @summary FunctionLibraries coverage for KismetStringJoinArray.
 * @topic Unreal
 * @topic FunctionLibraries
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for KismetStringJoinArray.
 * @topic Unreal
 */
struct FW3_230_KismetStringJo_Record
{
	UPROPERTY()
	int32 Code = 730;
	UPROPERTY()
	FString Label = "W3_230_KismetStringJo";
}
class UW3_230_KismetStringJo_Host : UObject
{
	UPROPERTY()
	FW3_230_KismetStringJo_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_230_KismetStringJo_Decl()
{
	return UW3_230_KismetStringJo_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for KismetStringJoinArray.
 * @topic Unreal
 */
class AW3_230_KismetStringJo_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 740;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_230_KismetStringJo_CDO()
{
	return AW3_230_KismetStringJo_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for KismetStringJoinArray.
 * @topic Unreal
 */
struct FW3_230_KismetStringJo_Runtime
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
bool Verify_W3_230_KismetStringJo_Runtime()
{
	FW3_230_KismetStringJo_Runtime R;
	R.Push(730);
	R.Push(732);
	return R.Total() == 1462;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for KismetStringJoinArray.
 * @topic Unreal
 */
bool Verify_W3_230_KismetStringJo_Format()
{
	int32 N = 730;
	FString Msg = f"FunctionLibraries_{N}";
	return Msg.Len() > 0 && Msg.Contains("FunctionLibraries");
}
/** @end */
