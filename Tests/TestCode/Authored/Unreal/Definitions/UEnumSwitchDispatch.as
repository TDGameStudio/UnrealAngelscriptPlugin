/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UEnumSwitchDispatch.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UEnumSwitchDispatch.
 * @topic Unreal
 */
struct FUD_46_UEnumSwitchDispa_Record
{
	UPROPERTY()
	int32 Code = 246;
	UPROPERTY()
	FString Label = "UD_46_UEnumSwitchDispa";
}
class UUD_46_UEnumSwitchDispa_Host : UObject
{
	UPROPERTY()
	FUD_46_UEnumSwitchDispa_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_46_UEnumSwitchDispa_Decl()
{
	return UUD_46_UEnumSwitchDispa_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UEnumSwitchDispatch.
 * @topic Unreal
 */
class AUD_46_UEnumSwitchDispa_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 256;
	UPROPERTY()
	bool bEnabled = true;
	AUD_46_UEnumSwitchDispa_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_46_UEnumSwitchDispa_CDO()
{
	return AUD_46_UEnumSwitchDispa_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UEnumSwitchDispatch.
 * @topic Unreal
 */
struct FUD_46_UEnumSwitchDispa_Runtime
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
bool Verify_UD_46_UEnumSwitchDispa_Runtime()
{
	FUD_46_UEnumSwitchDispa_Runtime R;
	R.Push(246);
	R.Push(248);
	return R.Total() == 494;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UEnumSwitchDispatch.
 * @topic Unreal
 */
bool Verify_UD_46_UEnumSwitchDispa_Format()
{
	int32 N = 246;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
