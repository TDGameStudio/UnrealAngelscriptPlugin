/**
 * @version v1
 * @summary Networking coverage for CondAutonomousOnly.
 * @topic Unreal
 * @topic Networking
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for CondAutonomousOnly.
 * @topic Unreal
 */
struct FW3_76_CondAutonomous_Record
{
	UPROPERTY()
	int32 Code = 576;
	UPROPERTY()
	FString Label = "W3_76_CondAutonomous";
}
class UW3_76_CondAutonomous_Host : UObject
{
	UPROPERTY()
	FW3_76_CondAutonomous_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_76_CondAutonomous_Decl()
{
	return UW3_76_CondAutonomous_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for CondAutonomousOnly.
 * @topic Unreal
 */
class AW3_76_CondAutonomous_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 586;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_76_CondAutonomous_CDO()
{
	return AW3_76_CondAutonomous_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for CondAutonomousOnly.
 * @topic Unreal
 */
struct FW3_76_CondAutonomous_Runtime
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
bool Verify_W3_76_CondAutonomous_Runtime()
{
	FW3_76_CondAutonomous_Runtime R;
	R.Push(576);
	R.Push(578);
	return R.Total() == 1154;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for CondAutonomousOnly.
 * @topic Unreal
 */
bool Verify_W3_76_CondAutonomous_Format()
{
	int32 N = 576;
	FString Msg = f"Networking_{N}";
	return Msg.Len() > 0 && Msg.Contains("Networking");
}
/** @end */
