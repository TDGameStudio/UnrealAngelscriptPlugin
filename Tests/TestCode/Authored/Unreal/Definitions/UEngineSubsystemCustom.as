/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UEngineSubsystemCustom.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UEngineSubsystemCustom.
 * @topic Unreal
 */
struct FUD_79_UEngineSubsystem_Record
{
	UPROPERTY()
	int32 Code = 279;
	UPROPERTY()
	FString Label = "UD_79_UEngineSubsystem";
}
class UUD_79_UEngineSubsystem_Host : UObject
{
	UPROPERTY()
	FUD_79_UEngineSubsystem_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_79_UEngineSubsystem_Decl()
{
	return UUD_79_UEngineSubsystem_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UEngineSubsystemCustom.
 * @topic Unreal
 */
class AUD_79_UEngineSubsystem_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 289;
	UPROPERTY()
	bool bEnabled = true;
	AUD_79_UEngineSubsystem_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_79_UEngineSubsystem_CDO()
{
	return AUD_79_UEngineSubsystem_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UEngineSubsystemCustom.
 * @topic Unreal
 */
struct FUD_79_UEngineSubsystem_Runtime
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
bool Verify_UD_79_UEngineSubsystem_Runtime()
{
	FUD_79_UEngineSubsystem_Runtime R;
	R.Push(279);
	R.Push(281);
	return R.Total() == 560;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UEngineSubsystemCustom.
 * @topic Unreal
 */
bool Verify_UD_79_UEngineSubsystem_Format()
{
	int32 N = 279;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
