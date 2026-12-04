/**
 * @version v1
 * @summary Real-world gameplay pattern coverage for BT_DecoratorObserverAbort.
 * @topic RealWorldGameplay
 * @topic BT
 */
/**
 * @begin state-machine
 * @summary Gameplay state transition check for BT_DecoratorObserverAbort.
 * @topic RealWorldGameplay
 */
struct FRW_2_BT_DecoratorObse_State
{
	UPROPERTY()
	int32 Stage = 2;
	UPROPERTY()
	float32 Progress = 0.0f;
	void Advance(float32 Delta) { Progress += Delta; if (Progress >= 1.0f) { Stage += 1; Progress = 0.0f; } }
}
bool Run_RW_2_BT_DecoratorObse_Tick()
{
	FRW_2_BT_DecoratorObse_State S;
	S.Advance(0.6f);
	S.Advance(0.5f);
	return S.Stage == 3;
}
/** @end */
/**
 * @begin actor-wiring
 * @summary Gameplay actor wiring check for BT_DecoratorObserverAbort.
 * @topic RealWorldGameplay
 */
class ARW_2_BT_DecoratorObse_Actor : AActor
{
	UPROPERTY()
	TArray<int32> ActiveIds;
	UFUNCTION()
	int32 RegisterId(int32 Id) { ActiveIds.Add(Id); return ActiveIds.Num(); }
}
bool Run_RW_2_BT_DecoratorObse_Actor() { return ARW_2_BT_DecoratorObse_Actor::StaticClass() != nullptr; }
/** @end */
