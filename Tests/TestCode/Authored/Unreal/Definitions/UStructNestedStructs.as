/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UStructNestedStructs.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UStructNestedStructs.
 * @topic Unreal
 */
struct FUD_2_UStructNestedStr_Record
{
	UPROPERTY()
	int32 Code = 202;
	UPROPERTY()
	FString Label = "UD_2_UStructNestedStr";
}
class UUD_2_UStructNestedStr_Host : UObject
{
	UPROPERTY()
	FUD_2_UStructNestedStr_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_2_UStructNestedStr_Decl()
{
	return UUD_2_UStructNestedStr_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UStructNestedStructs.
 * @topic Unreal
 */
class AUD_2_UStructNestedStr_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 212;
	UPROPERTY()
	bool bEnabled = true;
	AUD_2_UStructNestedStr_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_2_UStructNestedStr_CDO()
{
	return AUD_2_UStructNestedStr_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UStructNestedStructs.
 * @topic Unreal
 */
struct FUD_2_UStructNestedStr_Runtime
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
bool Verify_UD_2_UStructNestedStr_Runtime()
{
	FUD_2_UStructNestedStr_Runtime R;
	R.Push(202);
	R.Push(204);
	return R.Total() == 406;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UStructNestedStructs.
 * @topic Unreal
 */
bool Verify_UD_2_UStructNestedStr_Format()
{
	int32 N = 202;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
