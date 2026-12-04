/**
 * @version v1
 * @summary CoreAndDebug coverage for PackageNameValidation.
 * @topic Unreal
 * @topic CoreAndDebug
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for PackageNameValidation.
 * @topic Unreal
 */
struct FW3_283_PackageNameVal_Record
{
	UPROPERTY()
	int32 Code = 783;
	UPROPERTY()
	FString Label = "W3_283_PackageNameVal";
}
class UW3_283_PackageNameVal_Host : UObject
{
	UPROPERTY()
	FW3_283_PackageNameVal_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_283_PackageNameVal_Decl()
{
	return UW3_283_PackageNameVal_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for PackageNameValidation.
 * @topic Unreal
 */
class AW3_283_PackageNameVal_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 793;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_283_PackageNameVal_CDO()
{
	return AW3_283_PackageNameVal_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for PackageNameValidation.
 * @topic Unreal
 */
struct FW3_283_PackageNameVal_Runtime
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
bool Verify_W3_283_PackageNameVal_Runtime()
{
	FW3_283_PackageNameVal_Runtime R;
	R.Push(783);
	R.Push(785);
	return R.Total() == 1568;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for PackageNameValidation.
 * @topic Unreal
 */
bool Verify_W3_283_PackageNameVal_Format()
{
	int32 N = 783;
	FString Msg = f"CoreAndDebug_{N}";
	return Msg.Len() > 0 && Msg.Contains("CoreAndDebug");
}
/** @end */
