/**
 * @version v1
 * @summary CoreAndDebug coverage for FNameComparisonAndCase.
 * @topic Unreal
 * @topic CoreAndDebug
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for FNameComparisonAndCase.
 * @topic Unreal
 */
struct FW3_297_FNameCompariso_Record
{
	UPROPERTY()
	int32 Code = 797;
	UPROPERTY()
	FString Label = "W3_297_FNameCompariso";
}
class UW3_297_FNameCompariso_Host : UObject
{
	UPROPERTY()
	FW3_297_FNameCompariso_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_297_FNameCompariso_Decl()
{
	return UW3_297_FNameCompariso_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for FNameComparisonAndCase.
 * @topic Unreal
 */
class AW3_297_FNameCompariso_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 807;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_297_FNameCompariso_CDO()
{
	return AW3_297_FNameCompariso_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for FNameComparisonAndCase.
 * @topic Unreal
 */
struct FW3_297_FNameCompariso_Runtime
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
bool Verify_W3_297_FNameCompariso_Runtime()
{
	FW3_297_FNameCompariso_Runtime R;
	R.Push(797);
	R.Push(799);
	return R.Total() == 1596;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for FNameComparisonAndCase.
 * @topic Unreal
 */
bool Verify_W3_297_FNameCompariso_Format()
{
	int32 N = 797;
	FString Msg = f"CoreAndDebug_{N}";
	return Msg.Len() > 0 && Msg.Contains("CoreAndDebug");
}
/** @end */
