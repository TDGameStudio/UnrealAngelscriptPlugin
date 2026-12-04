/**
 * @version v1
 * @summary JIT performance benchmark for Bench_QuickSortIntArray.
 * @topic JITPerf
 */
/**
 * @begin int-bench
 * @summary Integer throughput benchmark for Bench_QuickSortIntArray.
 * @topic JITPerf
 */
int32 PERF_2_Bench_QuickSor_Run(int32 Iterations)
{
	int32 Acc = 2;
	for (int32 I = 1; I <= Iterations; ++I)
	{
		Acc = (Acc * 31 + I) & 0x7FFFFFFF;
	}
	return Acc;
}
bool Verify_PERF_2_Bench_QuickSor() { return PERF_2_Bench_QuickSor_Run(128) >= 0; }
/** @end */
/**
 * @begin float-bench
 * @summary Floating-point throughput benchmark for Bench_QuickSortIntArray.
 * @topic JITPerf
 */
float64 PERF_2_Bench_QuickSor_FloatBench(int32 Steps)
{
	float64 Pos = 2.0;
	float64 Vel = 1.25;
	for (int32 I = 0; I < Steps; ++I)
	{
		Pos += Vel * 0.016;
		Vel *= 0.999;
	}
	return Pos;
}
bool Verify_PERF_2_Bench_QuickSor_Float() { return PERF_2_Bench_QuickSor_FloatBench(64) > 2.0; }
/** @end */
