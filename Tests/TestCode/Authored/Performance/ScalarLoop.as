/**
 * @version v1
 * @summary Benchmark 1: Tight integer/float scalar loop with branching.
 * @topic Performance
 *
 * ScalarLoop // Benchmark 1: Tight integer/float scalar loop with branching.
 */
/**
 * @begin ScalarLoop
 * @summary Benchmark 1: Tight integer/float scalar loop with branching.
 * @topic Performance
 */
int32 Perf_ScalarLoop(int32 N)
{
	int32 Acc = 17;
	float64 FAcc = 1.25;
	for (int32 i = 1; i <= N; ++i)
	{
		if ((i & 3) == 0)
		{
			Acc += (i * 3) ^ (Acc >> 2);
		}
		else
		{
			Acc -= (i + 7);
		}
		FAcc += float64(i & 15) * 0.125;
	}
	return Acc + int32(FAcc);
}
/** @end */
