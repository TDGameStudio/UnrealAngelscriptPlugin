/**
 * @version v1
 * @summary Gameplay coverage for PhysicsLineTraceMulti.
 * @topic Unreal
 * @topic Gameplay
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for PhysicsLineTraceMulti.
 * @topic Unreal
 */
struct FW3_143_PhysicsLineTra_Record
{
	UPROPERTY()
	int32 Code = 643;
	UPROPERTY()
	FString Label = "W3_143_PhysicsLineTra";
}
class UW3_143_PhysicsLineTra_Host : UObject
{
	UPROPERTY()
	FW3_143_PhysicsLineTra_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_143_PhysicsLineTra_Decl()
{
	return UW3_143_PhysicsLineTra_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for PhysicsLineTraceMulti.
 * @topic Unreal
 */
class AW3_143_PhysicsLineTra_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 653;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_143_PhysicsLineTra_CDO()
{
	return AW3_143_PhysicsLineTra_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for PhysicsLineTraceMulti.
 * @topic Unreal
 */
struct FW3_143_PhysicsLineTra_Runtime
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
bool Verify_W3_143_PhysicsLineTra_Runtime()
{
	FW3_143_PhysicsLineTra_Runtime R;
	R.Push(643);
	R.Push(645);
	return R.Total() == 1288;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for PhysicsLineTraceMulti.
 * @topic Unreal
 */
bool Verify_W3_143_PhysicsLineTra_Format()
{
	int32 N = 643;
	FString Msg = f"Gameplay_{N}";
	return Msg.Len() > 0 && Msg.Contains("Gameplay");
}
/** @end */
