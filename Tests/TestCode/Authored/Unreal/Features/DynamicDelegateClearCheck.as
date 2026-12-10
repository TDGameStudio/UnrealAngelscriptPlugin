/**
 * @summary Dynamic delegate IsBound and Clear state machine checks.
 * @topic Unreal, Features, GameTest, UnrealApiBind, RuntimeTest
 */

/**
 * @begin clear-and-rebind-cycles
 * @summary Verify default unbound state, BindUFunction, Execute, and Clear().
 */
DECLARE_DYNAMIC_DELEGATE_OneParam(FFeatClearDel, int32, Delta);

UCLASS()
class UFeatClearReceiver : UObject
{
	int32 Sum = 0;

	UFUNCTION()
	void OnDelta(int32 Delta) { Sum += Delta; }
}

int VerifyGroup()
{
	UFeatClearReceiver Recv = Cast<UFeatClearReceiver>(NewObject(GetTransientPackage(), UFeatClearReceiver::StaticClass()));
	FFeatClearDel Del;
	if (Del.IsBound()) return 1;

	Del.BindUFunction(Recv, FName("OnDelta"));
	if (!Del.IsBound()) return 2;
	Del.Execute(5);
	if (Recv.Sum != 5) return 3;

	Del.Clear();
	if (Del.IsBound()) return 4;

	Del.BindUFunction(Recv, FName("OnDelta"));
	Del.Execute(7);
	if (Recv.Sum != 12) return 5;
	return 0;
}
/** @end */
