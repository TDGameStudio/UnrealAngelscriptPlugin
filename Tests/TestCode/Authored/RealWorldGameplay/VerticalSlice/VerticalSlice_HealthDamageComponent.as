/**
 * @version v1
 * @summary Real-world gameplay pattern coverage for VerticalSlice_HealthDamageComponent.
 * @topic RealWorldGameplay
 * @topic VerticalSlice
 */
/**
 * @begin state-machine
 * @summary Gameplay state transition check for VerticalSlice_HealthDamageComponent.
 * @topic RealWorldGameplay
 */
struct FRW_16_VerticalSlice_He_State
{
	UPROPERTY()
	int32 Stage = 16;
	UPROPERTY()
	float32 Progress = 0.0f;
	void Advance(float32 Delta) { Progress += Delta; if (Progress >= 1.0f) { Stage += 1; Progress = 0.0f; } }
}
bool Run_RW_16_VerticalSlice_He_Tick()
{
	FRW_16_VerticalSlice_He_State S;
	S.Advance(0.6f);
	S.Advance(0.5f);
	return S.Stage == 17;
}
/** @end */
/**
 * @begin actor-wiring
 * @summary Gameplay actor wiring check for VerticalSlice_HealthDamageComponent.
 * @topic RealWorldGameplay
 */
class ARW_16_VerticalSlice_He_Actor : AActor
{
	UPROPERTY()
	TArray<int32> ActiveIds;
	UFUNCTION()
	int32 RegisterId(int32 Id) { ActiveIds.Add(Id); return ActiveIds.Num(); }
}
bool Run_RW_16_VerticalSlice_He_Actor() { return ARW_16_VerticalSlice_He_Actor::StaticClass() != nullptr; }
/** @end */
