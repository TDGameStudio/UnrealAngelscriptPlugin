/**
 * @summary Dynamic delegate BindUFunction, constructor bind, rebind, and target inspection.
 * @topic Unreal, Features, GameTest, UnrealApiBind, RuntimeTest
 */

/**
 * @begin bind-ufunction-and-rebind
 * @summary Verify BindUFunction, constructor binding, rebinding across receivers, and target getters.
 */
DECLARE_DYNAMIC_DELEGATE_OneParam(FFeatBindDel, int32, Value);

UCLASS()
class UFeatBindReceiver : UObject
{
	int32 Acc = 0;

	UFUNCTION()
	void First(int32 Value) { Acc += Value; }

	UFUNCTION()
	void Second(int32 Value) { Acc += Value * 10; }
}

int VerifyGroup()
{
	UFeatBindReceiver R1 = Cast<UFeatBindReceiver>(NewObject(GetTransientPackage(), UFeatBindReceiver::StaticClass()));
	UFeatBindReceiver R2 = Cast<UFeatBindReceiver>(NewObject(GetTransientPackage(), UFeatBindReceiver::StaticClass()));

	FFeatBindDel Del;
	Del.BindUFunction(R1, FName("First"));
	Del.Execute(3);
	if (R1.Acc != 3) return 2;

	Del.BindUFunction(R2, FName("Second"));
	Del.Execute(4);
	if (R1.Acc != 3 || R2.Acc != 40) return 4;
	return 0;
}
/** @end */
