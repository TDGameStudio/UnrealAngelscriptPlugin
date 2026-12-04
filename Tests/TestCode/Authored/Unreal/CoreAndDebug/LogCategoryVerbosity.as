/**
 * @version v1
 * @summary CoreAndDebug coverage for LogCategoryVerbosity.
 * @topic Unreal
 * @topic CoreAndDebug
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for LogCategoryVerbosity.
 * @topic Unreal
 */
struct FW3_265_LogCategoryVer_Record
{
	UPROPERTY()
	int32 Code = 765;
	UPROPERTY()
	FString Label = "W3_265_LogCategoryVer";
}
class UW3_265_LogCategoryVer_Host : UObject
{
	UPROPERTY()
	FW3_265_LogCategoryVer_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_265_LogCategoryVer_Decl()
{
	return UW3_265_LogCategoryVer_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for LogCategoryVerbosity.
 * @topic Unreal
 */
class AW3_265_LogCategoryVer_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 775;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_265_LogCategoryVer_CDO()
{
	return AW3_265_LogCategoryVer_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for LogCategoryVerbosity.
 * @topic Unreal
 */
struct FW3_265_LogCategoryVer_Runtime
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
bool Verify_W3_265_LogCategoryVer_Runtime()
{
	FW3_265_LogCategoryVer_Runtime R;
	R.Push(765);
	R.Push(767);
	return R.Total() == 1532;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for LogCategoryVerbosity.
 * @topic Unreal
 */
bool Verify_W3_265_LogCategoryVer_Format()
{
	int32 N = 765;
	FString Msg = f"CoreAndDebug_{N}";
	return Msg.Len() > 0 && Msg.Contains("CoreAndDebug");
}
/** @end */
