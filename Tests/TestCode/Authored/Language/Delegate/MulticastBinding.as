/**
 * @summary Ordinary multicast delegate Add, Remove, Broadcast, Clear, copy isolation, and reentrancy.
 * @topic Language, Delegate, CoreHost, Positive, JIT
 */

/**
 * @begin multicast-lifecycle-and-copy
 * @summary Multicast add, handle removal, copy isolation, and clear.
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
