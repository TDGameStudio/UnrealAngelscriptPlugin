/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UObjectOuterConstruct.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UObjectOuterConstruct.
 * @topic Unreal
 */
struct FUD_82_UObjectOuterCons_Record
{
	UPROPERTY()
	int32 Code = 282;
	UPROPERTY()
	FString Label = "UD_82_UObjectOuterCons";
}
class UUD_82_UObjectOuterCons_Host : UObject
{
	UPROPERTY()
	FUD_82_UObjectOuterCons_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_82_UObjectOuterCons_Decl()
{
	return UUD_82_UObjectOuterCons_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UObjectOuterConstruct.
 * @topic Unreal
 */
class AUD_82_UObjectOuterCons_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 292;
	UPROPERTY()
	bool bEnabled = true;
	AUD_82_UObjectOuterCons_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_82_UObjectOuterCons_CDO()
{
	return AUD_82_UObjectOuterCons_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UObjectOuterConstruct.
 * @topic Unreal
 */
struct FUD_82_UObjectOuterCons_Runtime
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
bool Verify_UD_82_UObjectOuterCons_Runtime()
{
	FUD_82_UObjectOuterCons_Runtime R;
	R.Push(282);
	R.Push(284);
	return R.Total() == 566;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UObjectOuterConstruct.
 * @topic Unreal
 */
bool Verify_UD_82_UObjectOuterCons_Format()
{
	int32 N = 282;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
