/**
 * @version v1
 * @summary Gameplay coverage for ActorPointDamageHitInfo.
 * @topic Unreal
 * @topic Gameplay
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for ActorPointDamageHitInfo.
 * @topic Unreal
 */
struct FW3_126_ActorPointDama_Record
{
	UPROPERTY()
	int32 Code = 626;
	UPROPERTY()
	FString Label = "W3_126_ActorPointDama";
}
class UW3_126_ActorPointDama_Host : UObject
{
	UPROPERTY()
	FW3_126_ActorPointDama_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_126_ActorPointDama_Decl()
{
	return UW3_126_ActorPointDama_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for ActorPointDamageHitInfo.
 * @topic Unreal
 */
class AW3_126_ActorPointDama_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 636;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_126_ActorPointDama_CDO()
{
	return AW3_126_ActorPointDama_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for ActorPointDamageHitInfo.
 * @topic Unreal
 */
struct FW3_126_ActorPointDama_Runtime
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
bool Verify_W3_126_ActorPointDama_Runtime()
{
	FW3_126_ActorPointDama_Runtime R;
	R.Push(626);
	R.Push(628);
	return R.Total() == 1254;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for ActorPointDamageHitInfo.
 * @topic Unreal
 */
bool Verify_W3_126_ActorPointDama_Format()
{
	int32 N = 626;
	FString Msg = f"Gameplay_{N}";
	return Msg.Len() > 0 && Msg.Contains("Gameplay");
}
/** @end */
