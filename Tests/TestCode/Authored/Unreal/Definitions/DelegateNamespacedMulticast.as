/**
 * @summary Multicast delegate targeting namespaced handler functions.
 * @topic Unreal, Definitions, GameTest, UnrealApiBind, RuntimeTest
 */

/**
 * @begin namespaced-multicast-delegate
 * @summary Add, broadcast, and remove a namespaced multicast handler.
 */
DECLARE_MULTICAST_DELEGATE_OneParam(FNsOnAlert, int32);

namespace DelNsMulti
{
	int32 GSeen = 0;

	void HandleAlert(int32 Code)
	{
		GSeen += Code;
	}
}

int VerifyGroup()
{
	DelNsMulti::GSeen = 0;
	FNsOnAlert OnAlert;
	uint64 H = OnAlert.Add(DelNsMulti::HandleAlert);
	OnAlert.Broadcast(7);
	OnAlert.Broadcast(3);
	if (DelNsMulti::GSeen != 10) return 1;
	OnAlert.Remove(H);
	OnAlert.Clear();
	if (OnAlert.IsBound()) return 2;
	return 0;
}
/** @end */
