/**
 * @version v1
 * @summary Real-world gameplay pattern coverage for VerticalSlice_QuestStateMachine.
 * @topic RealWorldGameplay
 * @topic VerticalSlice
 */
/**
 * @begin state-machine
 * @summary Gameplay state transition check for VerticalSlice_QuestStateMachine.
 * @topic RealWorldGameplay
 */
struct FRW_17_VerticalSlice_Qu_State
{
	UPROPERTY()
	int32 Stage = 17;
	UPROPERTY()
	float32 Progress = 0.0f;
	void Advance(float32 Delta) { Progress += Delta; if (Progress >= 1.0f) { Stage += 1; Progress = 0.0f; } }
}
bool Run_RW_17_VerticalSlice_Qu_Tick()
{
	FRW_17_VerticalSlice_Qu_State S;
	S.Advance(0.6f);
	S.Advance(0.5f);
	return S.Stage == 18;
}
/** @end */
/**
 * @begin actor-wiring
 * @summary Gameplay actor wiring check for VerticalSlice_QuestStateMachine.
 * @topic RealWorldGameplay
 */
class ARW_17_VerticalSlice_Qu_Actor : AActor
{
	UPROPERTY()
	TArray<int32> ActiveIds;
	UFUNCTION()
	int32 RegisterId(int32 Id) { ActiveIds.Add(Id); return ActiveIds.Num(); }
}
bool Run_RW_17_VerticalSlice_Qu_Actor() { return ARW_17_VerticalSlice_Qu_Actor::StaticClass() != nullptr; }
/** @end */
