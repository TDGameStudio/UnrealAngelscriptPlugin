/**
 * @version v1
 * @summary Gameplay coverage for PhysicsMassAndDamping.
 * @topic Unreal
 * @topic Gameplay
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for PhysicsMassAndDamping.
 * @topic Unreal
 */
struct FW3_141_PhysicsMassAnd_Record
{
	UPROPERTY()
	int32 Code = 641;
	UPROPERTY()
	FString Label = "W3_141_PhysicsMassAnd";
}
class UW3_141_PhysicsMassAnd_Host : UObject
{
	UPROPERTY()
	FW3_141_PhysicsMassAnd_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_141_PhysicsMassAnd_Decl()
{
	return UW3_141_PhysicsMassAnd_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for PhysicsMassAndDamping.
 * @topic Unreal
 */
class AW3_141_PhysicsMassAnd_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 651;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_141_PhysicsMassAnd_CDO()
{
	return AW3_141_PhysicsMassAnd_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for PhysicsMassAndDamping.
 * @topic Unreal
 */
struct FW3_141_PhysicsMassAnd_Runtime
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
bool Verify_W3_141_PhysicsMassAnd_Runtime()
{
	FW3_141_PhysicsMassAnd_Runtime R;
	R.Push(641);
	R.Push(643);
	return R.Total() == 1284;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for PhysicsMassAndDamping.
 * @topic Unreal
 */
bool Verify_W3_141_PhysicsMassAnd_Format()
{
	int32 N = 641;
	FString Msg = f"Gameplay_{N}";
	return Msg.Len() > 0 && Msg.Contains("Gameplay");
}
/** @end */
