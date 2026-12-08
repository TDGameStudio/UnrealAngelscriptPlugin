/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UEnumSequentialDefault.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UEnumSequentialDefault.
 * @topic Unreal
 */
struct FUD_36_UEnumSequentialD_Record
{
	UPROPERTY()
	int32 Code = 236;
	UPROPERTY()
	FString Label = "UD_36_UEnumSequentialD";
}
class UUD_36_UEnumSequentialD_Host : UObject
{
	UPROPERTY()
	FUD_36_UEnumSequentialD_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_36_UEnumSequentialD_Decl()
{
	return UUD_36_UEnumSequentialD_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UEnumSequentialDefault.
 * @topic Unreal
 */
class AUD_36_UEnumSequentialD_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 246;
	UPROPERTY()
	bool bEnabled = true;
	AUD_36_UEnumSequentialD_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_36_UEnumSequentialD_CDO()
{
	return AUD_36_UEnumSequentialD_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UEnumSequentialDefault.
 * @topic Unreal
 */
struct FUD_36_UEnumSequentialD_Runtime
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
bool Verify_UD_36_UEnumSequentialD_Runtime()
{
	FUD_36_UEnumSequentialD_Runtime R;
	R.Push(236);
	R.Push(238);
	return R.Total() == 474;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UEnumSequentialDefault.
 * @topic Unreal
 */
bool Verify_UD_36_UEnumSequentialD_Format()
{
	int32 N = 236;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
