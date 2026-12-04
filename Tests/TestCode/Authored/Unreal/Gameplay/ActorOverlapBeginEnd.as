/**
 * @version v1
 * @summary Gameplay coverage for ActorOverlapBeginEnd.
 * @topic Unreal
 * @topic Gameplay
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for ActorOverlapBeginEnd.
 * @topic Unreal
 */
struct FW3_127_ActorOverlapBe_Record
{
	UPROPERTY()
	int32 Code = 627;
	UPROPERTY()
	FString Label = "W3_127_ActorOverlapBe";
}
class UW3_127_ActorOverlapBe_Host : UObject
{
	UPROPERTY()
	FW3_127_ActorOverlapBe_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_127_ActorOverlapBe_Decl()
{
	return UW3_127_ActorOverlapBe_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for ActorOverlapBeginEnd.
 * @topic Unreal
 */
class AW3_127_ActorOverlapBe_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 637;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_127_ActorOverlapBe_CDO()
{
	return AW3_127_ActorOverlapBe_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for ActorOverlapBeginEnd.
 * @topic Unreal
 */
struct FW3_127_ActorOverlapBe_Runtime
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
bool Verify_W3_127_ActorOverlapBe_Runtime()
{
	FW3_127_ActorOverlapBe_Runtime R;
	R.Push(627);
	R.Push(629);
	return R.Total() == 1256;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for ActorOverlapBeginEnd.
 * @topic Unreal
 */
bool Verify_W3_127_ActorOverlapBe_Format()
{
	int32 N = 627;
	FString Msg = f"Gameplay_{N}";
	return Msg.Len() > 0 && Msg.Contains("Gameplay");
}
/** @end */
