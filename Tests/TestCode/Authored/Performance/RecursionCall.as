/**
 * @version v1
 * @summary Benchmark 2: Recursive Fibonacci stressing function call overhead.
 * @topic Performance
 *
 * RecursionCall // Benchmark 2: Recursive Fibonacci stressing function call overhead.
 */
/**
 * @begin RecursionCall
 * @summary Benchmark 2: Recursive Fibonacci stressing function call overhead.
 * @topic Performance
 */
int32 Perf_Fib(int32 N)
{
	if (N <= 1)
	{
		return N;
	}
	return Perf_Fib(N - 1) + Perf_Fib(N - 2);
}
/** @end */
