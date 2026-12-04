/**
 * @version v1
 * @summary JIT performance benchmark for Bench_ContainerFilterTransform.
 * @topic JITPerf
 */
/**
 * @begin int-bench
 * @summary Integer throughput benchmark for Bench_ContainerFilterTransform.
 * @topic JITPerf
 */
int32 PERF_11_Bench_Containe_Run(int32 Iterations)
{
	int32 Acc = 11;
	for (int32 I = 1; I <= Iterations; ++I)
	{
		Acc = (Acc * 31 + I) & 0x7FFFFFFF;
	}
	return Acc;
}
bool Verify_PERF_11_Bench_Containe() { return PERF_11_Bench_Containe_Run(128) >= 0; }
/** @end */
/**
 * @begin float-bench
 * @summary Floating-point throughput benchmark for Bench_ContainerFilterTransform.
 * @topic JITPerf
 */
float64 PERF_11_Bench_Containe_FloatBench(int32 Steps)
{
	float64 Pos = 11.0;
	float64 Vel = 1.25;
	for (int32 I = 0; I < Steps; ++I)
	{
		Pos += Vel * 0.016;
		Vel *= 0.999;
	}
	return Pos;
}
bool Verify_PERF_11_Bench_Containe_Float() { return PERF_11_Bench_Containe_FloatBench(64) > 11.0; }
/** @end */
