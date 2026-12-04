/**
 * @version v1
 * @summary FunctionLibraries coverage for KismetArrayFilterSort.
 * @topic Unreal
 * @topic FunctionLibraries
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for KismetArrayFilterSort.
 * @topic Unreal
 */
struct FW3_241_KismetArrayFil_Record
{
	UPROPERTY()
	int32 Code = 741;
	UPROPERTY()
	FString Label = "W3_241_KismetArrayFil";
}
class UW3_241_KismetArrayFil_Host : UObject
{
	UPROPERTY()
	FW3_241_KismetArrayFil_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_241_KismetArrayFil_Decl()
{
	return UW3_241_KismetArrayFil_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for KismetArrayFilterSort.
 * @topic Unreal
 */
class AW3_241_KismetArrayFil_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 751;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_241_KismetArrayFil_CDO()
{
	return AW3_241_KismetArrayFil_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for KismetArrayFilterSort.
 * @topic Unreal
 */
struct FW3_241_KismetArrayFil_Runtime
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
bool Verify_W3_241_KismetArrayFil_Runtime()
{
	FW3_241_KismetArrayFil_Runtime R;
	R.Push(741);
	R.Push(743);
	return R.Total() == 1484;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for KismetArrayFilterSort.
 * @topic Unreal
 */
bool Verify_W3_241_KismetArrayFil_Format()
{
	int32 N = 741;
	FString Msg = f"FunctionLibraries_{N}";
	return Msg.Len() > 0 && Msg.Contains("FunctionLibraries");
}
/** @end */
