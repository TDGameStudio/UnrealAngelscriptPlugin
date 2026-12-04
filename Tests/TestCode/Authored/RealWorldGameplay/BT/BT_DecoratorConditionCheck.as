/**
 * @version v1
 * @summary Real-world gameplay pattern coverage for BT_DecoratorConditionCheck.
 * @topic RealWorldGameplay
 * @topic BT
 */
/**
 * @begin state-machine
 * @summary Gameplay state transition check for BT_DecoratorConditionCheck.
 * @topic RealWorldGameplay
 */
struct FRW_1_BT_DecoratorCond_State
{
	UPROPERTY()
	int32 Stage = 1;
	UPROPERTY()
	float32 Progress = 0.0f;
	void Advance(float32 Delta) { Progress += Delta; if (Progress >= 1.0f) { Stage += 1; Progress = 0.0f; } }
}
bool Run_RW_1_BT_DecoratorCond_Tick()
{
	FRW_1_BT_DecoratorCond_State S;
	S.Advance(0.6f);
	S.Advance(0.5f);
	return S.Stage == 2;
}
/** @end */
/**
 * @begin actor-wiring
 * @summary Gameplay actor wiring check for BT_DecoratorConditionCheck.
 * @topic RealWorldGameplay
 */
class ARW_1_BT_DecoratorCond_Actor : AActor
{
	UPROPERTY()
	TArray<int32> ActiveIds;
	UFUNCTION()
	int32 RegisterId(int32 Id) { ActiveIds.Add(Id); return ActiveIds.Num(); }
}
bool Run_RW_1_BT_DecoratorCond_Actor() { return ARW_1_BT_DecoratorCond_Actor::StaticClass() != nullptr; }
/** @end */
