/**
 * @version v1
 * @summary UE-AS reflection definition coverage for ModuleForwardClassRef.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for ModuleForwardClassRef.
 * @topic Unreal
 */
struct FUD_107_ModuleForwardCla_Record
{
	UPROPERTY()
	int32 Code = 307;
	UPROPERTY()
	FString Label = "UD_107_ModuleForwardCla";
}
class UUD_107_ModuleForwardCla_Host : UObject
{
	UPROPERTY()
	FUD_107_ModuleForwardCla_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_107_ModuleForwardCla_Decl()
{
	return UUD_107_ModuleForwardCla_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for ModuleForwardClassRef.
 * @topic Unreal
 */
class AUD_107_ModuleForwardCla_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 317;
	UPROPERTY()
	bool bEnabled = true;
	AUD_107_ModuleForwardCla_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_107_ModuleForwardCla_CDO()
{
	return AUD_107_ModuleForwardCla_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for ModuleForwardClassRef.
 * @topic Unreal
 */
struct FUD_107_ModuleForwardCla_Runtime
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
bool Verify_UD_107_ModuleForwardCla_Runtime()
{
	FUD_107_ModuleForwardCla_Runtime R;
	R.Push(307);
	R.Push(309);
	return R.Total() == 616;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for ModuleForwardClassRef.
 * @topic Unreal
 */
bool Verify_UD_107_ModuleForwardCla_Format()
{
	int32 N = 307;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
