/**
 * @version v1
 * @summary Real-world gameplay pattern coverage for EnhancedInput_ActionTriggered.
 * @topic RealWorldGameplay
 * @topic EnhancedInput
 */
/**
 * @begin state-machine
 * @summary Gameplay state transition check for EnhancedInput_ActionTriggered.
 * @topic RealWorldGameplay
 */
struct FRW_6_EnhancedInput_Ac_State
{
	UPROPERTY()
	int32 Stage = 6;
	UPROPERTY()
	float32 Progress = 0.0f;
	void Advance(float32 Delta) { Progress += Delta; if (Progress >= 1.0f) { Stage += 1; Progress = 0.0f; } }
}
bool Run_RW_6_EnhancedInput_Ac_Tick()
{
	FRW_6_EnhancedInput_Ac_State S;
	S.Advance(0.6f);
	S.Advance(0.5f);
	return S.Stage == 7;
}
/** @end */
/**
 * @begin actor-wiring
 * @summary Gameplay actor wiring check for EnhancedInput_ActionTriggered.
 * @topic RealWorldGameplay
 */
class ARW_6_EnhancedInput_Ac_Actor : AActor
{
	UPROPERTY()
	TArray<int32> ActiveIds;
	UFUNCTION()
	int32 RegisterId(int32 Id) { ActiveIds.Add(Id); return ActiveIds.Num(); }
}
bool Run_RW_6_EnhancedInput_Ac_Actor() { return ARW_6_EnhancedInput_Ac_Actor::StaticClass() != nullptr; }
/** @end */
