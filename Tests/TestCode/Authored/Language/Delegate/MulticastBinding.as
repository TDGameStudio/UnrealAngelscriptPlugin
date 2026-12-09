/**
 * @version v1
 * @summary Ordinary multicast delegate Add, Remove, Broadcast, Clear, copy isolation, and reentrancy.
 * @topic Language
 * @topic Delegate
 *
 * multicast-lifecycle-and-copy    // Multicast add, handle removal, copy isolation, and clear.
 */
/**
 * @begin multicast-lifecycle-and-copy
 * @summary Multicast add, handle removal, copy isolation, and clear.
 * @topic Delegate
 */
DECLARE_MULTICAST_DELEGATE_OneParam(FOnStep, int);

int GSum = 0;
void AddOne(int X) { GSum += X; }
void AddDouble(int X) { GSum += X * 2; }

int ExerciseMulticast()
{
	FOnStep Bus;
	uint64 H1 = Bus.Add(AddOne);
	uint64 H2 = Bus.Add(AddDouble);

	FOnStep Snapshot = Bus;
	Bus.Remove(H1);
	Bus.Broadcast(10);
	Snapshot.Broadcast(1);

	Bus.Remove(H2);
	Bus.Clear();
	return GSum;
}
/** @end */
