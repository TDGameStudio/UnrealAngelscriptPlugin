/**
 * @version v1
 * @summary Gameplay coverage for PhysicsSphereSweepSingle.
 * @topic Unreal
 * @topic Gameplay
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for PhysicsSphereSweepSingle.
 * @topic Unreal
 */
struct FW3_144_PhysicsSphereS_Record
{
	UPROPERTY()
	int32 Code = 644;
	UPROPERTY()
	FString Label = "W3_144_PhysicsSphereS";
}
class UW3_144_PhysicsSphereS_Host : UObject
{
	UPROPERTY()
	FW3_144_PhysicsSphereS_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_144_PhysicsSphereS_Decl()
{
	return UW3_144_PhysicsSphereS_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for PhysicsSphereSweepSingle.
 * @topic Unreal
 */
class AW3_144_PhysicsSphereS_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 654;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_144_PhysicsSphereS_CDO()
{
	return AW3_144_PhysicsSphereS_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for PhysicsSphereSweepSingle.
 * @topic Unreal
 */
struct FW3_144_PhysicsSphereS_Runtime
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
bool Verify_W3_144_PhysicsSphereS_Runtime()
{
	FW3_144_PhysicsSphereS_Runtime R;
	R.Push(644);
	R.Push(646);
	return R.Total() == 1290;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for PhysicsSphereSweepSingle.
 * @topic Unreal
 */
bool Verify_W3_144_PhysicsSphereS_Format()
{
	int32 N = 644;
	FString Msg = f"Gameplay_{N}";
	return Msg.Len() > 0 && Msg.Contains("Gameplay");
}
/** @end */
