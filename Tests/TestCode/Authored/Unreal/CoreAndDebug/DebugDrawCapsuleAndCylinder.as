/**
 * @version v1
 * @summary CoreAndDebug coverage for DebugDrawCapsuleAndCylinder.
 * @topic Unreal
 * @topic CoreAndDebug
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for DebugDrawCapsuleAndCylinder.
 * @topic Unreal
 */
struct FW3_269_DebugDrawCapsu_Record
{
	UPROPERTY()
	int32 Code = 769;
	UPROPERTY()
	FString Label = "W3_269_DebugDrawCapsu";
}
class UW3_269_DebugDrawCapsu_Host : UObject
{
	UPROPERTY()
	FW3_269_DebugDrawCapsu_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_269_DebugDrawCapsu_Decl()
{
	return UW3_269_DebugDrawCapsu_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for DebugDrawCapsuleAndCylinder.
 * @topic Unreal
 */
class AW3_269_DebugDrawCapsu_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 779;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_269_DebugDrawCapsu_CDO()
{
	return AW3_269_DebugDrawCapsu_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for DebugDrawCapsuleAndCylinder.
 * @topic Unreal
 */
struct FW3_269_DebugDrawCapsu_Runtime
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
bool Verify_W3_269_DebugDrawCapsu_Runtime()
{
	FW3_269_DebugDrawCapsu_Runtime R;
	R.Push(769);
	R.Push(771);
	return R.Total() == 1540;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for DebugDrawCapsuleAndCylinder.
 * @topic Unreal
 */
bool Verify_W3_269_DebugDrawCapsu_Format()
{
	int32 N = 769;
	FString Msg = f"CoreAndDebug_{N}";
	return Msg.Len() > 0 && Msg.Contains("CoreAndDebug");
}
/** @end */
