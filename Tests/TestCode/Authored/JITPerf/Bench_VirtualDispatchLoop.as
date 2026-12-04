/**
 * @version v1
 * @summary JIT performance benchmark for Bench_VirtualDispatchLoop.
 * @topic JITPerf
 */
/**
 * @begin int-bench
 * @summary Integer throughput benchmark for Bench_VirtualDispatchLoop.
 * @topic JITPerf
 */
int32 PERF_7_Bench_VirtualD_Run(int32 Iterations)
{
	int32 Acc = 7;
	for (int32 I = 1; I <= Iterations; ++I)
	{
		Acc = (Acc * 31 + I) & 0x7FFFFFFF;
	}
	return Acc;
}
bool Verify_PERF_7_Bench_VirtualD() { return PERF_7_Bench_VirtualD_Run(128) >= 0; }
/** @end */
/**
 * @begin float-bench
 * @summary Floating-point throughput benchmark for Bench_VirtualDispatchLoop.
 * @topic JITPerf
 */
float64 PERF_7_Bench_VirtualD_FloatBench(int32 Steps)
{
	float64 Pos = 7.0;
	float64 Vel = 1.25;
	for (int32 I = 0; I < Steps; ++I)
	{
		Pos += Vel * 0.016;
		Vel *= 0.999;
	}
	return Pos;
}
bool Verify_PERF_7_Bench_VirtualD_Float() { return PERF_7_Bench_VirtualD_FloatBench(64) > 7.0; }
/** @end */
