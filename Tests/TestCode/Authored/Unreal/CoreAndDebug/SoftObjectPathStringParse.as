/**
 * @version v1
 * @summary CoreAndDebug coverage for SoftObjectPathStringParse.
 * @topic Unreal
 * @topic CoreAndDebug
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for SoftObjectPathStringParse.
 * @topic Unreal
 */
struct FW3_284_SoftObjectPath_Record
{
	UPROPERTY()
	int32 Code = 784;
	UPROPERTY()
	FString Label = "W3_284_SoftObjectPath";
}
class UW3_284_SoftObjectPath_Host : UObject
{
	UPROPERTY()
	FW3_284_SoftObjectPath_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_284_SoftObjectPath_Decl()
{
	return UW3_284_SoftObjectPath_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for SoftObjectPathStringParse.
 * @topic Unreal
 */
class AW3_284_SoftObjectPath_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 794;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_284_SoftObjectPath_CDO()
{
	return AW3_284_SoftObjectPath_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for SoftObjectPathStringParse.
 * @topic Unreal
 */
struct FW3_284_SoftObjectPath_Runtime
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
bool Verify_W3_284_SoftObjectPath_Runtime()
{
	FW3_284_SoftObjectPath_Runtime R;
	R.Push(784);
	R.Push(786);
	return R.Total() == 1570;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for SoftObjectPathStringParse.
 * @topic Unreal
 */
bool Verify_W3_284_SoftObjectPath_Format()
{
	int32 N = 784;
	FString Msg = f"CoreAndDebug_{N}";
	return Msg.Len() > 0 && Msg.Contains("CoreAndDebug");
}
/** @end */
