/**
 * @version v1
 * @summary Real-world gameplay pattern coverage for ConstructionScript_DynamicMaterial.
 * @topic RealWorldGameplay
 * @topic ConstructionScript
 */
/**
 * @begin state-machine
 * @summary Gameplay state transition check for ConstructionScript_DynamicMaterial.
 * @topic RealWorldGameplay
 */
struct FRW_12_ConstructionScri_State
{
	UPROPERTY()
	int32 Stage = 12;
	UPROPERTY()
	float32 Progress = 0.0f;
	void Advance(float32 Delta) { Progress += Delta; if (Progress >= 1.0f) { Stage += 1; Progress = 0.0f; } }
}
bool Run_RW_12_ConstructionScri_Tick()
{
	FRW_12_ConstructionScri_State S;
	S.Advance(0.6f);
	S.Advance(0.5f);
	return S.Stage == 13;
}
/** @end */
/**
 * @begin actor-wiring
 * @summary Gameplay actor wiring check for ConstructionScript_DynamicMaterial.
 * @topic RealWorldGameplay
 */
class ARW_12_ConstructionScri_Actor : AActor
{
	UPROPERTY()
	TArray<int32> ActiveIds;
	UFUNCTION()
	int32 RegisterId(int32 Id) { ActiveIds.Add(Id); return ActiveIds.Num(); }
}
bool Run_RW_12_ConstructionScri_Actor() { return ARW_12_ConstructionScri_Actor::StaticClass() != nullptr; }
/** @end */
