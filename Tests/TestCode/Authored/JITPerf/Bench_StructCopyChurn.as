/**
 * @version v1
 * @summary JIT performance benchmark for Bench_StructCopyChurn.
 * @topic JITPerf
 */
/**
 * @begin int-bench
 * @summary Integer throughput benchmark for Bench_StructCopyChurn.
 * @topic JITPerf
 */
int32 PERF_8_Bench_StructCo_Run(int32 Iterations)
{
	int32 Acc = 8;
	for (int32 I = 1; I <= Iterations; ++I)
	{
		Acc = (Acc * 31 + I) & 0x7FFFFFFF;
	}
	return Acc;
}
bool Verify_PERF_8_Bench_StructCo() { return PERF_8_Bench_StructCo_Run(128) >= 0; }
/** @end */
/**
 * @begin float-bench
 * @summary Floating-point throughput benchmark for Bench_StructCopyChurn.
 * @topic JITPerf
 */
float64 PERF_8_Bench_StructCo_FloatBench(int32 Steps)
{
	float64 Pos = 8.0;
	float64 Vel = 1.25;
	for (int32 I = 0; I < Steps; ++I)
	{
		Pos += Vel * 0.016;
		Vel *= 0.999;
	}
	return Pos;
}
bool Verify_PERF_8_Bench_StructCo_Float() { return PERF_8_Bench_StructCo_FloatBench(64) > 8.0; }
/** @end */
