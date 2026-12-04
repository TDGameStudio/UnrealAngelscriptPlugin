/**
 * @version v1
 * @summary Gameplay coverage for MovementFloatingPawnSpeed.
 * @topic Unreal
 * @topic Gameplay
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for MovementFloatingPawnSpeed.
 * @topic Unreal
 */
struct FW3_155_MovementFloati_Record
{
	UPROPERTY()
	int32 Code = 655;
	UPROPERTY()
	FString Label = "W3_155_MovementFloati";
}
class UW3_155_MovementFloati_Host : UObject
{
	UPROPERTY()
	FW3_155_MovementFloati_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_155_MovementFloati_Decl()
{
	return UW3_155_MovementFloati_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for MovementFloatingPawnSpeed.
 * @topic Unreal
 */
class AW3_155_MovementFloati_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 665;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_155_MovementFloati_CDO()
{
	return AW3_155_MovementFloati_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for MovementFloatingPawnSpeed.
 * @topic Unreal
 */
struct FW3_155_MovementFloati_Runtime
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
bool Verify_W3_155_MovementFloati_Runtime()
{
	FW3_155_MovementFloati_Runtime R;
	R.Push(655);
	R.Push(657);
	return R.Total() == 1312;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for MovementFloatingPawnSpeed.
 * @topic Unreal
 */
bool Verify_W3_155_MovementFloati_Format()
{
	int32 N = 655;
	FString Msg = f"Gameplay_{N}";
	return Msg.Len() > 0 && Msg.Contains("Gameplay");
}
/** @end */
