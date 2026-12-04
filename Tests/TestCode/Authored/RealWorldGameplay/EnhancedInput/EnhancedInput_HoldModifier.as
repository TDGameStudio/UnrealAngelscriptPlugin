/**
 * @version v1
 * @summary Real-world gameplay pattern coverage for EnhancedInput_HoldModifier.
 * @topic RealWorldGameplay
 * @topic EnhancedInput
 */
/**
 * @begin state-machine
 * @summary Gameplay state transition check for EnhancedInput_HoldModifier.
 * @topic RealWorldGameplay
 */
struct FRW_8_EnhancedInput_Ho_State
{
	UPROPERTY()
	int32 Stage = 8;
	UPROPERTY()
	float32 Progress = 0.0f;
	void Advance(float32 Delta) { Progress += Delta; if (Progress >= 1.0f) { Stage += 1; Progress = 0.0f; } }
}
bool Run_RW_8_EnhancedInput_Ho_Tick()
{
	FRW_8_EnhancedInput_Ho_State S;
	S.Advance(0.6f);
	S.Advance(0.5f);
	return S.Stage == 9;
}
/** @end */
/**
 * @begin actor-wiring
 * @summary Gameplay actor wiring check for EnhancedInput_HoldModifier.
 * @topic RealWorldGameplay
 */
class ARW_8_EnhancedInput_Ho_Actor : AActor
{
	UPROPERTY()
	TArray<int32> ActiveIds;
	UFUNCTION()
	int32 RegisterId(int32 Id) { ActiveIds.Add(Id); return ActiveIds.Num(); }
}
bool Run_RW_8_EnhancedInput_Ho_Actor() { return ARW_8_EnhancedInput_Ho_Actor::StaticClass() != nullptr; }
/** @end */
