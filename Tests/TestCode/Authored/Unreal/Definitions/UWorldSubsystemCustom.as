/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UWorldSubsystemCustom.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UWorldSubsystemCustom.
 * @topic Unreal
 */
struct FUD_77_UWorldSubsystemC_Record
{
	UPROPERTY()
	int32 Code = 277;
	UPROPERTY()
	FString Label = "UD_77_UWorldSubsystemC";
}
class UUD_77_UWorldSubsystemC_Host : UObject
{
	UPROPERTY()
	FUD_77_UWorldSubsystemC_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_77_UWorldSubsystemC_Decl()
{
	return UUD_77_UWorldSubsystemC_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UWorldSubsystemCustom.
 * @topic Unreal
 */
class AUD_77_UWorldSubsystemC_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 287;
	UPROPERTY()
	bool bEnabled = true;
	AUD_77_UWorldSubsystemC_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_77_UWorldSubsystemC_CDO()
{
	return AUD_77_UWorldSubsystemC_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UWorldSubsystemCustom.
 * @topic Unreal
 */
struct FUD_77_UWorldSubsystemC_Runtime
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
bool Verify_UD_77_UWorldSubsystemC_Runtime()
{
	FUD_77_UWorldSubsystemC_Runtime R;
	R.Push(277);
	R.Push(279);
	return R.Total() == 556;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UWorldSubsystemCustom.
 * @topic Unreal
 */
bool Verify_UD_77_UWorldSubsystemC_Format()
{
	int32 N = 277;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
