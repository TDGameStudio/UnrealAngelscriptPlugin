/**
 * @summary USTRUCT holding a dynamic single-cast delegate UPROPERTY field.
 * @topic Unreal, Definitions, GameTest, UnrealApiBind, RuntimeTest
 */

/**
 * @begin ustruct-single-delegate-field
 * @summary Bind and execute dynamic single-cast delegate fields stored in USTRUCT instances.
 */
DECLARE_DYNAMIC_DELEGATE_RetVal_OneParam(int32, FStructSingleCb, int32, Value);

USTRUCT()
struct FCallbackSlot
{
	UPROPERTY()
	int32 Id = 0;

	UPROPERTY()
	FStructSingleCb Callback;
}

UCLASS()
class UStructDelReceiver : UObject
{
	UFUNCTION()
	int32 PlusOne(int32 Value) { return Value + 1; }

	UFUNCTION()
	int32 TimesThree(int32 Value) { return Value * 3; }
}

int VerifyGroup()
{
	UStructDelReceiver Recv = Cast<UStructDelReceiver>(NewObject(GetTransientPackage(), UStructDelReceiver::StaticClass()));

	FCallbackSlot SlotA;
	SlotA.Id = 1;
	SlotA.Callback.BindUFunction(Recv, FName("PlusOne"));

	FCallbackSlot SlotB;
	SlotB.Id = 2;
	SlotB.Callback.BindUFunction(Recv, FName("TimesThree"));

	if (SlotA.Callback.Execute(10) != 11) return 1;
	if (SlotB.Callback.Execute(10) != 30) return 2;
	return 0;
}
/** @end */
