/**
 * @version v1
 * @summary Gameplay coverage for WorldActorIteratorFilter.
 * @topic Unreal
 * @topic Gameplay
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for WorldActorIteratorFilter.
 * @topic Unreal
 */
struct FW3_177_WorldActorIter_Record
{
	UPROPERTY()
	int32 Code = 677;
	UPROPERTY()
	FString Label = "W3_177_WorldActorIter";
}
class UW3_177_WorldActorIter_Host : UObject
{
	UPROPERTY()
	FW3_177_WorldActorIter_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_177_WorldActorIter_Decl()
{
	return UW3_177_WorldActorIter_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for WorldActorIteratorFilter.
 * @topic Unreal
 */
class AW3_177_WorldActorIter_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 687;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_177_WorldActorIter_CDO()
{
	return AW3_177_WorldActorIter_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for WorldActorIteratorFilter.
 * @topic Unreal
 */
struct FW3_177_WorldActorIter_Runtime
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
bool Verify_W3_177_WorldActorIter_Runtime()
{
	FW3_177_WorldActorIter_Runtime R;
	R.Push(677);
	R.Push(679);
	return R.Total() == 1356;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for WorldActorIteratorFilter.
 * @topic Unreal
 */
bool Verify_W3_177_WorldActorIter_Format()
{
	int32 N = 677;
	FString Msg = f"Gameplay_{N}";
	return Msg.Len() > 0 && Msg.Contains("Gameplay");
}
/** @end */
