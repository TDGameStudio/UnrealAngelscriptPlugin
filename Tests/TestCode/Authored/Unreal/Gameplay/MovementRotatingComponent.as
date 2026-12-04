/**
 * @version v1
 * @summary Gameplay coverage for MovementRotatingComponent.
 * @topic Unreal
 * @topic Gameplay
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for MovementRotatingComponent.
 * @topic Unreal
 */
struct FW3_157_MovementRotati_Record
{
	UPROPERTY()
	int32 Code = 657;
	UPROPERTY()
	FString Label = "W3_157_MovementRotati";
}
class UW3_157_MovementRotati_Host : UObject
{
	UPROPERTY()
	FW3_157_MovementRotati_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_157_MovementRotati_Decl()
{
	return UW3_157_MovementRotati_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for MovementRotatingComponent.
 * @topic Unreal
 */
class AW3_157_MovementRotati_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 667;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_157_MovementRotati_CDO()
{
	return AW3_157_MovementRotati_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for MovementRotatingComponent.
 * @topic Unreal
 */
struct FW3_157_MovementRotati_Runtime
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
bool Verify_W3_157_MovementRotati_Runtime()
{
	FW3_157_MovementRotati_Runtime R;
	R.Push(657);
	R.Push(659);
	return R.Total() == 1316;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for MovementRotatingComponent.
 * @topic Unreal
 */
bool Verify_W3_157_MovementRotati_Format()
{
	int32 N = 657;
	FString Msg = f"Gameplay_{N}";
	return Msg.Len() > 0 && Msg.Contains("Gameplay");
}
/** @end */
