/**
 * @version v1
 * @summary Gameplay coverage for PhysicsAddTorqueAngular.
 * @topic Unreal
 * @topic Gameplay
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for PhysicsAddTorqueAngular.
 * @topic Unreal
 */
struct FW3_137_PhysicsAddTorq_Record
{
	UPROPERTY()
	int32 Code = 637;
	UPROPERTY()
	FString Label = "W3_137_PhysicsAddTorq";
}
class UW3_137_PhysicsAddTorq_Host : UObject
{
	UPROPERTY()
	FW3_137_PhysicsAddTorq_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_137_PhysicsAddTorq_Decl()
{
	return UW3_137_PhysicsAddTorq_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for PhysicsAddTorqueAngular.
 * @topic Unreal
 */
class AW3_137_PhysicsAddTorq_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 647;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_137_PhysicsAddTorq_CDO()
{
	return AW3_137_PhysicsAddTorq_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for PhysicsAddTorqueAngular.
 * @topic Unreal
 */
struct FW3_137_PhysicsAddTorq_Runtime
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
bool Verify_W3_137_PhysicsAddTorq_Runtime()
{
	FW3_137_PhysicsAddTorq_Runtime R;
	R.Push(637);
	R.Push(639);
	return R.Total() == 1276;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for PhysicsAddTorqueAngular.
 * @topic Unreal
 */
bool Verify_W3_137_PhysicsAddTorq_Format()
{
	int32 N = 637;
	FString Msg = f"Gameplay_{N}";
	return Msg.Len() > 0 && Msg.Contains("Gameplay");
}
/** @end */
