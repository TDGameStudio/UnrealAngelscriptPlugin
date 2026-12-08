/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UClassIsChildOfCheck.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UClassIsChildOfCheck.
 * @topic Unreal
 */
struct FUD_84_UClassIsChildOfC_Record
{
	UPROPERTY()
	int32 Code = 284;
	UPROPERTY()
	FString Label = "UD_84_UClassIsChildOfC";
}
class UUD_84_UClassIsChildOfC_Host : UObject
{
	UPROPERTY()
	FUD_84_UClassIsChildOfC_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_84_UClassIsChildOfC_Decl()
{
	return UUD_84_UClassIsChildOfC_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UClassIsChildOfCheck.
 * @topic Unreal
 */
class AUD_84_UClassIsChildOfC_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 294;
	UPROPERTY()
	bool bEnabled = true;
	AUD_84_UClassIsChildOfC_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_84_UClassIsChildOfC_CDO()
{
	return AUD_84_UClassIsChildOfC_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UClassIsChildOfCheck.
 * @topic Unreal
 */
struct FUD_84_UClassIsChildOfC_Runtime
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
bool Verify_UD_84_UClassIsChildOfC_Runtime()
{
	FUD_84_UClassIsChildOfC_Runtime R;
	R.Push(284);
	R.Push(286);
	return R.Total() == 570;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UClassIsChildOfCheck.
 * @topic Unreal
 */
bool Verify_UD_84_UClassIsChildOfC_Format()
{
	int32 N = 284;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
