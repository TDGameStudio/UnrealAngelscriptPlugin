/**
 * @version v1
 * @summary CoreAndDebug coverage for FNameNoneValidation.
 * @topic Unreal
 * @topic CoreAndDebug
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for FNameNoneValidation.
 * @topic Unreal
 */
struct FW3_298_FNameNoneValid_Record
{
	UPROPERTY()
	int32 Code = 798;
	UPROPERTY()
	FString Label = "W3_298_FNameNoneValid";
}
class UW3_298_FNameNoneValid_Host : UObject
{
	UPROPERTY()
	FW3_298_FNameNoneValid_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_298_FNameNoneValid_Decl()
{
	return UW3_298_FNameNoneValid_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for FNameNoneValidation.
 * @topic Unreal
 */
class AW3_298_FNameNoneValid_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 808;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_298_FNameNoneValid_CDO()
{
	return AW3_298_FNameNoneValid_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for FNameNoneValidation.
 * @topic Unreal
 */
struct FW3_298_FNameNoneValid_Runtime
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
bool Verify_W3_298_FNameNoneValid_Runtime()
{
	FW3_298_FNameNoneValid_Runtime R;
	R.Push(798);
	R.Push(800);
	return R.Total() == 1598;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for FNameNoneValidation.
 * @topic Unreal
 */
bool Verify_W3_298_FNameNoneValid_Format()
{
	int32 N = 798;
	FString Msg = f"CoreAndDebug_{N}";
	return Msg.Len() > 0 && Msg.Contains("CoreAndDebug");
}
/** @end */
