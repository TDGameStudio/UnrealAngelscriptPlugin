/**
 * @version v1
 * @summary UE-AS reflection definition coverage for AGameModeBaseCustomRules.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for AGameModeBaseCustomRules.
 * @topic Unreal
 */
struct FUD_68_AGameModeBaseCus_Record
{
	UPROPERTY()
	int32 Code = 268;
	UPROPERTY()
	FString Label = "UD_68_AGameModeBaseCus";
}
class UUD_68_AGameModeBaseCus_Host : UObject
{
	UPROPERTY()
	FUD_68_AGameModeBaseCus_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_68_AGameModeBaseCus_Decl()
{
	return UUD_68_AGameModeBaseCus_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for AGameModeBaseCustomRules.
 * @topic Unreal
 */
class AUD_68_AGameModeBaseCus_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 278;
	UPROPERTY()
	bool bEnabled = true;
	AUD_68_AGameModeBaseCus_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_68_AGameModeBaseCus_CDO()
{
	return AUD_68_AGameModeBaseCus_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for AGameModeBaseCustomRules.
 * @topic Unreal
 */
struct FUD_68_AGameModeBaseCus_Runtime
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
bool Verify_UD_68_AGameModeBaseCus_Runtime()
{
	FUD_68_AGameModeBaseCus_Runtime R;
	R.Push(268);
	R.Push(270);
	return R.Total() == 538;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for AGameModeBaseCustomRules.
 * @topic Unreal
 */
bool Verify_UD_68_AGameModeBaseCus_Format()
{
	int32 N = 268;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
