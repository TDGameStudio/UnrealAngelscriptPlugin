/**
 * @summary USTRUCT holding a dynamic multicast delegate UPROPERTY field with copy isolation.
 * @topic Unreal, Definitions, GameTest, UnrealApiBind, RuntimeTest
 */

/**
 * @begin ustruct-multicast-delegate-field
 * @summary Copy USTRUCT containing a dynamic multicast delegate and verify independent broadcasts.
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FStructMultiCb, int32, Delta);

USTRUCT()
struct FEventChannelStruct
{
	UPROPERTY()
	FStructMultiCb OnPulse;
}

UCLASS()
class UStructMultiReceiver : UObject
{
	int32 CountA = 0;
	int32 CountB = 0;

	UFUNCTION()
	void AddA(int32 Delta) { CountA += Delta; }

	UFUNCTION()
	void AddB(int32 Delta) { CountB += Delta; }
}

int VerifyGroup()
{
	UStructMultiReceiver Recv = Cast<UStructMultiReceiver>(NewObject(GetTransientPackage(), UStructMultiReceiver::StaticClass()));

	FEventChannelStruct Ch1;
	Ch1.OnPulse.AddDynamic(Recv, FName("AddA"));

	FEventChannelStruct Ch2;
	Ch2.OnPulse.AddDynamic(Recv, FName("AddA"));
	Ch2.OnPulse.AddDynamic(Recv, FName("AddB"));

	Ch1.OnPulse.Broadcast(3);
	if (Recv.CountA != 3 || Recv.CountB != 0) return 1;

	Ch2.OnPulse.Broadcast(5);
	if (Recv.CountA != 8 || Recv.CountB != 5) return 2;
	return 0;
}
/** @end */
