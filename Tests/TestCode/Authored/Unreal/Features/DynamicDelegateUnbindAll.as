/**
 * @summary Multicast RemoveAll and Clear checks.
 * @topic Unreal, Features, GameTest, UnrealApiBind, RuntimeTest
 */

/**
 * @begin multicast-dedup-unbind-and-unbind-object
 * @summary Verify AddDynamic multi-listener broadcast, RemoveAll, and re-adding a single receiver.
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FUnbindTestEvent, int32, Value);

UCLASS()
class UUnbindReceiver : UObject
{
	int32 A = 0;
	int32 B = 0;

	UFUNCTION() void OnA(int32 Value) { A += Value; }
	UFUNCTION() void OnB(int32 Value) { B += Value; }
}

int VerifyGroup()
{
	UUnbindReceiver R1 = Cast<UUnbindReceiver>(NewObject(GetTransientPackage(), UUnbindReceiver::StaticClass()));
	UUnbindReceiver R2 = Cast<UUnbindReceiver>(NewObject(GetTransientPackage(), UUnbindReceiver::StaticClass()));

	FUnbindTestEvent Ev;
	Ev.AddDynamic(R1, FName("OnA"));
	Ev.AddDynamic(R1, FName("OnB"));
	Ev.AddDynamic(R2, FName("OnA"));

	Ev.Broadcast(1);
	if (R1.A != 1 || R1.B != 1 || R2.A != 1) return 1;

	Ev.RemoveAll();
	if (Ev.IsBound()) return 2;

	Ev.AddDynamic(R2, FName("OnA"));
	Ev.Broadcast(4);
	if (R1.A != 1 || R1.B != 1 || R2.A != 5) return 3;

	Ev.Clear();
	if (Ev.IsBound()) return 4;
	return 0;
}
/** @end */
