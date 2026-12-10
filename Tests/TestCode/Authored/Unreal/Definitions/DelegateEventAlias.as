/**
 * @summary Dynamic multicast BlueprintAssignable event dispatcher on UObject.
 * @topic Unreal, Definitions, GameTest, UnrealApiBind, RuntimeTest
 */

/**
 * @begin blueprint-assignable-event-dispatcher
 * @summary Verify UPROPERTY(BlueprintAssignable) dynamic multicast delegate dispatch and unbind.
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnHealthChangedEvent, int32, OldHp, int32, NewHp);

UCLASS()
class UHealthComponentMock : UObject
{
	UPROPERTY(BlueprintAssignable)
	FOnHealthChangedEvent OnHealthChanged;

	int32 Hp = 100;

	void SetHp(int32 NewHp)
	{
		int32 OldHp = Hp;
		Hp = NewHp;
		OnHealthChanged.Broadcast(OldHp, NewHp);
	}
}

UCLASS()
class UHealthObserverMock : UObject
{
	int32 LastDelta = 0;
	int32 CallCount = 0;

	UFUNCTION()
	void HandleHealthChanged(int32 OldHp, int32 NewHp)
	{
		LastDelta = NewHp - OldHp;
		CallCount += 1;
	}
}

int VerifyGroup()
{
	UHealthComponentMock Comp = Cast<UHealthComponentMock>(NewObject(GetTransientPackage(), UHealthComponentMock::StaticClass()));
	UHealthObserverMock Obs = Cast<UHealthObserverMock>(NewObject(GetTransientPackage(), UHealthObserverMock::StaticClass()));

	Comp.OnHealthChanged.AddDynamic(Obs, FName("HandleHealthChanged"));
	Comp.SetHp(75);
	if (Obs.CallCount != 1 || Obs.LastDelta != -25) return 1;

	Comp.OnHealthChanged.RemoveAll(Obs);
	Comp.SetHp(50);
	if (Obs.CallCount != 1) return 2;
	return 0;
}
/** @end */
