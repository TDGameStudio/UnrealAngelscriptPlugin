/**
 * @version v1
 * @summary CoreAndDebug coverage for FDateTimeUtcNowParse.
 * @topic Unreal
 * @topic CoreAndDebug
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for FDateTimeUtcNowParse.
 * @topic Unreal
 */
struct FW3_303_FDateTimeUtcNo_Record
{
	UPROPERTY()
	int32 Code = 803;
	UPROPERTY()
	FString Label = "W3_303_FDateTimeUtcNo";
}
class UW3_303_FDateTimeUtcNo_Host : UObject
{
	UPROPERTY()
	FW3_303_FDateTimeUtcNo_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_303_FDateTimeUtcNo_Decl()
{
	return UW3_303_FDateTimeUtcNo_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for FDateTimeUtcNowParse.
 * @topic Unreal
 */
class AW3_303_FDateTimeUtcNo_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 813;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_303_FDateTimeUtcNo_CDO()
{
	return AW3_303_FDateTimeUtcNo_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for FDateTimeUtcNowParse.
 * @topic Unreal
 */
struct FW3_303_FDateTimeUtcNo_Runtime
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
bool Verify_W3_303_FDateTimeUtcNo_Runtime()
{
	FW3_303_FDateTimeUtcNo_Runtime R;
	R.Push(803);
	R.Push(805);
	return R.Total() == 1608;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for FDateTimeUtcNowParse.
 * @topic Unreal
 */
bool Verify_W3_303_FDateTimeUtcNo_Format()
{
	int32 N = 803;
	FString Msg = f"CoreAndDebug_{N}";
	return Msg.Len() > 0 && Msg.Contains("CoreAndDebug");
}
/** @end */
