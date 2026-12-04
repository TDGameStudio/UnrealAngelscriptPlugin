/**
 * @version v1
 * @summary Real-world gameplay pattern coverage for EnhancedInput_Axis2DMoveLook.
 * @topic RealWorldGameplay
 * @topic EnhancedInput
 */
/**
 * @begin state-machine
 * @summary Gameplay state transition check for EnhancedInput_Axis2DMoveLook.
 * @topic RealWorldGameplay
 */
struct FRW_7_EnhancedInput_Ax_State
{
	UPROPERTY()
	int32 Stage = 7;
	UPROPERTY()
	float32 Progress = 0.0f;
	void Advance(float32 Delta) { Progress += Delta; if (Progress >= 1.0f) { Stage += 1; Progress = 0.0f; } }
}
bool Run_RW_7_EnhancedInput_Ax_Tick()
{
	FRW_7_EnhancedInput_Ax_State S;
	S.Advance(0.6f);
	S.Advance(0.5f);
	return S.Stage == 8;
}
/** @end */
/**
 * @begin actor-wiring
 * @summary Gameplay actor wiring check for EnhancedInput_Axis2DMoveLook.
 * @topic RealWorldGameplay
 */
class ARW_7_EnhancedInput_Ax_Actor : AActor
{
	UPROPERTY()
	TArray<int32> ActiveIds;
	UFUNCTION()
	int32 RegisterId(int32 Id) { ActiveIds.Add(Id); return ActiveIds.Num(); }
}
bool Run_RW_7_EnhancedInput_Ax_Actor() { return ARW_7_EnhancedInput_Ax_Actor::StaticClass() != nullptr; }
/** @end */
