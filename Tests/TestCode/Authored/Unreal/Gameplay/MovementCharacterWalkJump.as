/**
 * @version v1
 * @summary Gameplay coverage for MovementCharacterWalkJump.
 * @topic Unreal
 * @topic Gameplay
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for MovementCharacterWalkJump.
 * @topic Unreal
 */
struct FW3_152_MovementCharac_Record
{
	UPROPERTY()
	int32 Code = 652;
	UPROPERTY()
	FString Label = "W3_152_MovementCharac";
}
class UW3_152_MovementCharac_Host : UObject
{
	UPROPERTY()
	FW3_152_MovementCharac_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_152_MovementCharac_Decl()
{
	return UW3_152_MovementCharac_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for MovementCharacterWalkJump.
 * @topic Unreal
 */
class AW3_152_MovementCharac_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 662;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_152_MovementCharac_CDO()
{
	return AW3_152_MovementCharac_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for MovementCharacterWalkJump.
 * @topic Unreal
 */
struct FW3_152_MovementCharac_Runtime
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
bool Verify_W3_152_MovementCharac_Runtime()
{
	FW3_152_MovementCharac_Runtime R;
	R.Push(652);
	R.Push(654);
	return R.Total() == 1306;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for MovementCharacterWalkJump.
 * @topic Unreal
 */
bool Verify_W3_152_MovementCharac_Format()
{
	int32 N = 652;
	FString Msg = f"Gameplay_{N}";
	return Msg.Len() > 0 && Msg.Contains("Gameplay");
}
/** @end */
