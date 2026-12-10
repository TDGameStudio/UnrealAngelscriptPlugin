/**
 * @summary FAngelscriptDelegateWithPayload bind, payload forwarding, rebind, and ExecuteIfBound.
 * @topic Unreal, Features, GameTest, UnrealApiBind, RuntimeTest
 */

/**
 * @begin payload-delegate-lifecycle
 * @summary Verify FAngelscriptDelegateWithPayload with no payload, int32 payload, rebind replacement, and reset.
 */
UCLASS()
class UPayloadDelReceiver : UObject
{
	int32 NoPayloadCount = 0;
	int32 LastIntPayload = 0;

	UFUNCTION()
	void OnNoPayload()
	{
		NoPayloadCount += 1;
	}

	UFUNCTION()
	void OnIntPayload(int32 Value)
	{
		LastIntPayload += Value;
	}
}

int VerifyGroup()
{
	UPayloadDelReceiver R = Cast<UPayloadDelReceiver>(NewObject(GetTransientPackage(), UPayloadDelReceiver::StaticClass()));

	FAngelscriptDelegateWithPayload Del;
	if (Del.IsBound()) return 1;
	Del.ExecuteIfBound();
	if (R.NoPayloadCount != 0) return 2;

	Del.BindUFunction(R, FName("OnNoPayload"));
	if (!Del.IsBound()) return 3;
	Del.ExecuteIfBound();
	if (R.NoPayloadCount != 1) return 4;

	int32 FirstPayload = 17;
	Del.BindWithPayload(R, FName("OnIntPayload"), FirstPayload);
	Del.ExecuteIfBound();
	if (R.LastIntPayload != 17) return 5;

	int32 SecondPayload = 25;
	Del.BindWithPayload(R, FName("OnIntPayload"), SecondPayload);
	Del.ExecuteIfBound();
	if (R.LastIntPayload != 42) return 6;

	Del = FAngelscriptDelegateWithPayload();
	if (Del.IsBound()) return 7;
	Del.ExecuteIfBound();
	if (R.LastIntPayload != 42) return 8;
	return 0;
}
/** @end */
