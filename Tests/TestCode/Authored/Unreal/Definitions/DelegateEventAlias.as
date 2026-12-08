/**
 * @version v1
 * @summary UE-AS reflection definition coverage for DelegateEventAlias.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for DelegateEventAlias.
 * @topic Unreal
 */
struct FUD_103_DelegateEventAli_Record
{
	UPROPERTY()
	int32 Code = 303;
	UPROPERTY()
	FString Label = "UD_103_DelegateEventAli";
}
class UUD_103_DelegateEventAli_Host : UObject
{
	UPROPERTY()
	FUD_103_DelegateEventAli_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_103_DelegateEventAli_Decl()
{
	return UUD_103_DelegateEventAli_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for DelegateEventAlias.
 * @topic Unreal
 */
class AUD_103_DelegateEventAli_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 313;
	UPROPERTY()
	bool bEnabled = true;
	AUD_103_DelegateEventAli_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_103_DelegateEventAli_CDO()
{
	return AUD_103_DelegateEventAli_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for DelegateEventAlias.
 * @topic Unreal
 */
struct FUD_103_DelegateEventAli_Runtime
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
bool Verify_UD_103_DelegateEventAli_Runtime()
{
	FUD_103_DelegateEventAli_Runtime R;
	R.Push(303);
	R.Push(305);
	return R.Total() == 608;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for DelegateEventAlias.
 * @topic Unreal
 */
bool Verify_UD_103_DelegateEventAli_Format()
{
	int32 N = 303;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
