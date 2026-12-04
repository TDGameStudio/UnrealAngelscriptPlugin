/**
 * @version v1
 * @summary Gameplay coverage for PhysicsPhysicalMaterialProps.
 * @topic Unreal
 * @topic Gameplay
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for PhysicsPhysicalMaterialProps.
 * @topic Unreal
 */
struct FW3_146_PhysicsPhysica_Record
{
	UPROPERTY()
	int32 Code = 646;
	UPROPERTY()
	FString Label = "W3_146_PhysicsPhysica";
}
class UW3_146_PhysicsPhysica_Host : UObject
{
	UPROPERTY()
	FW3_146_PhysicsPhysica_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_146_PhysicsPhysica_Decl()
{
	return UW3_146_PhysicsPhysica_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for PhysicsPhysicalMaterialProps.
 * @topic Unreal
 */
class AW3_146_PhysicsPhysica_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 656;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_146_PhysicsPhysica_CDO()
{
	return AW3_146_PhysicsPhysica_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for PhysicsPhysicalMaterialProps.
 * @topic Unreal
 */
struct FW3_146_PhysicsPhysica_Runtime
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
bool Verify_W3_146_PhysicsPhysica_Runtime()
{
	FW3_146_PhysicsPhysica_Runtime R;
	R.Push(646);
	R.Push(648);
	return R.Total() == 1294;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for PhysicsPhysicalMaterialProps.
 * @topic Unreal
 */
bool Verify_W3_146_PhysicsPhysica_Format()
{
	int32 N = 646;
	FString Msg = f"Gameplay_{N}";
	return Msg.Len() > 0 && Msg.Contains("Gameplay");
}
/** @end */
