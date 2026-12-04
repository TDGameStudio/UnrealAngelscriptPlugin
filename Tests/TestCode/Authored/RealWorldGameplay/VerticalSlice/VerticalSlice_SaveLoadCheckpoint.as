/**
 * @version v1
 * @summary Real-world gameplay pattern coverage for VerticalSlice_SaveLoadCheckpoint.
 * @topic RealWorldGameplay
 * @topic VerticalSlice
 */
/**
 * @begin state-machine
 * @summary Gameplay state transition check for VerticalSlice_SaveLoadCheckpoint.
 * @topic RealWorldGameplay
 */
struct FRW_22_VerticalSlice_Sa_State
{
	UPROPERTY()
	int32 Stage = 22;
	UPROPERTY()
	float32 Progress = 0.0f;
	void Advance(float32 Delta) { Progress += Delta; if (Progress >= 1.0f) { Stage += 1; Progress = 0.0f; } }
}
bool Run_RW_22_VerticalSlice_Sa_Tick()
{
	FRW_22_VerticalSlice_Sa_State S;
	S.Advance(0.6f);
	S.Advance(0.5f);
	return S.Stage == 23;
}
/** @end */
/**
 * @begin actor-wiring
 * @summary Gameplay actor wiring check for VerticalSlice_SaveLoadCheckpoint.
 * @topic RealWorldGameplay
 */
class ARW_22_VerticalSlice_Sa_Actor : AActor
{
	UPROPERTY()
	TArray<int32> ActiveIds;
	UFUNCTION()
	int32 RegisterId(int32 Id) { ActiveIds.Add(Id); return ActiveIds.Num(); }
}
bool Run_RW_22_VerticalSlice_Sa_Actor() { return ARW_22_VerticalSlice_Sa_Actor::StaticClass() != nullptr; }
/** @end */
