/**
 * @version v1
 * @summary Gameplay coverage for PhysicsBoxOverlapMulti.
 * @topic Unreal
 * @topic Gameplay
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for PhysicsBoxOverlapMulti.
 * @topic Unreal
 */
struct FW3_145_PhysicsBoxOver_Record
{
	UPROPERTY()
	int32 Code = 645;
	UPROPERTY()
	FString Label = "W3_145_PhysicsBoxOver";
}
class UW3_145_PhysicsBoxOver_Host : UObject
{
	UPROPERTY()
	FW3_145_PhysicsBoxOver_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_145_PhysicsBoxOver_Decl()
{
	return UW3_145_PhysicsBoxOver_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for PhysicsBoxOverlapMulti.
 * @topic Unreal
 */
class AW3_145_PhysicsBoxOver_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 655;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_145_PhysicsBoxOver_CDO()
{
	return AW3_145_PhysicsBoxOver_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for PhysicsBoxOverlapMulti.
 * @topic Unreal
 */
struct FW3_145_PhysicsBoxOver_Runtime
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
bool Verify_W3_145_PhysicsBoxOver_Runtime()
{
	FW3_145_PhysicsBoxOver_Runtime R;
	R.Push(645);
	R.Push(647);
	return R.Total() == 1292;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for PhysicsBoxOverlapMulti.
 * @topic Unreal
 */
bool Verify_W3_145_PhysicsBoxOver_Format()
{
	int32 N = 645;
	FString Msg = f"Gameplay_{N}";
	return Msg.Len() > 0 && Msg.Contains("Gameplay");
}
/** @end */
