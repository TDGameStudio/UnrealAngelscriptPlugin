/**
 * @version v1
 * @summary Real-world gameplay pattern coverage for VerticalSlice_ProjectilePoolManager.
 * @topic RealWorldGameplay
 * @topic VerticalSlice
 */
/**
 * @begin state-machine
 * @summary Gameplay state transition check for VerticalSlice_ProjectilePoolManager.
 * @topic RealWorldGameplay
 */
struct FRW_19_VerticalSlice_Pr_State
{
	UPROPERTY()
	int32 Stage = 19;
	UPROPERTY()
	float32 Progress = 0.0f;
	void Advance(float32 Delta) { Progress += Delta; if (Progress >= 1.0f) { Stage += 1; Progress = 0.0f; } }
}
bool Run_RW_19_VerticalSlice_Pr_Tick()
{
	FRW_19_VerticalSlice_Pr_State S;
	S.Advance(0.6f);
	S.Advance(0.5f);
	return S.Stage == 20;
}
/** @end */
/**
 * @begin actor-wiring
 * @summary Gameplay actor wiring check for VerticalSlice_ProjectilePoolManager.
 * @topic RealWorldGameplay
 */
class ARW_19_VerticalSlice_Pr_Actor : AActor
{
	UPROPERTY()
	TArray<int32> ActiveIds;
	UFUNCTION()
	int32 RegisterId(int32 Id) { ActiveIds.Add(Id); return ActiveIds.Num(); }
}
bool Run_RW_19_VerticalSlice_Pr_Actor() { return ARW_19_VerticalSlice_Pr_Actor::StaticClass() != nullptr; }
/** @end */
