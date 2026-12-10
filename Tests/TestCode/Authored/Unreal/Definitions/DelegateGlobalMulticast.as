/**
 * @summary Global dynamic multicast delegate declaration, multi-listener broadcast, and RemoveAll/Clear.
 * @topic Unreal, Definitions, GameTest, UnrealApiBind, RuntimeTest
 */

/**
 * @begin global-dynamic-multicast-lifecycle
 * @summary AddDynamic, Broadcast, RemoveAll, and Clear on global multicast delegate.
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FGlobalMultiEvent, int32, Delta, FName, Tag);

UCLASS()
class UGlobalMultiReceiver : UObject
{
	int32 Total = 0;
	FName LastTag;

	UFUNCTION()
	void HandleA(int32 Delta, FName Tag)
	{
		Total += Delta;
		LastTag = Tag;
	}

	UFUNCTION()
	void HandleB(int32 Delta, FName Tag)
	{
		Total += Delta * 10;
		LastTag = Tag;
	}
}

int VerifyGroup()
{
	UGlobalMultiReceiver R1 = Cast<UGlobalMultiReceiver>(NewObject(GetTransientPackage(), UGlobalMultiReceiver::StaticClass()));
	UGlobalMultiReceiver R2 = Cast<UGlobalMultiReceiver>(NewObject(GetTransientPackage(), UGlobalMultiReceiver::StaticClass()));

	FGlobalMultiEvent Event;
	if (Event.IsBound()) return 1;

	Event.AddDynamic(R1, FName("HandleA"));
	Event.AddDynamic(R1, FName("HandleB"));
	Event.AddDynamic(R2, FName("HandleA"));
	if (!Event.IsBound()) return 3;

	Event.Broadcast(2, FName("Tick"));
	if (R1.Total != 22 || R2.Total != 2) return 4;
	if (R1.LastTag != FName("Tick")) return 5;

	Event.RemoveAll();
	if (Event.IsBound()) return 6;
	Event.Broadcast(1, FName("AfterRemoveAll"));
	if (R1.Total != 22 || R2.Total != 2) return 7;
	return 0;
}
/** @end */
