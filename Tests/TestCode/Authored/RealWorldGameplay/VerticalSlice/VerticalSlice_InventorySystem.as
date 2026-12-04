/**
 * @version v1
 * @summary Real-world gameplay pattern coverage for VerticalSlice_InventorySystem.
 * @topic RealWorldGameplay
 * @topic VerticalSlice
 */
/**
 * @begin state-machine
 * @summary Gameplay state transition check for VerticalSlice_InventorySystem.
 * @topic RealWorldGameplay
 */
struct FRW_15_VerticalSlice_In_State
{
	UPROPERTY()
	int32 Stage = 15;
	UPROPERTY()
	float32 Progress = 0.0f;
	void Advance(float32 Delta) { Progress += Delta; if (Progress >= 1.0f) { Stage += 1; Progress = 0.0f; } }
}
bool Run_RW_15_VerticalSlice_In_Tick()
{
	FRW_15_VerticalSlice_In_State S;
	S.Advance(0.6f);
	S.Advance(0.5f);
	return S.Stage == 16;
}
/** @end */
/**
 * @begin actor-wiring
 * @summary Gameplay actor wiring check for VerticalSlice_InventorySystem.
 * @topic RealWorldGameplay
 */
class ARW_15_VerticalSlice_In_Actor : AActor
{
	UPROPERTY()
	TArray<int32> ActiveIds;
	UFUNCTION()
	int32 RegisterId(int32 Id) { ActiveIds.Add(Id); return ActiveIds.Num(); }
}
bool Run_RW_15_VerticalSlice_In_Actor() { return ARW_15_VerticalSlice_In_Actor::StaticClass() != nullptr; }
/** @end */
