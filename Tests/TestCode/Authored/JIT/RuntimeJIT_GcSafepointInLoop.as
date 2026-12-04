/**
 * @version v1
 * @summary StaticJIT and RuntimeJIT parity coverage for RuntimeJIT_GcSafepointInLoop.
 * @topic JIT
 * @topic RuntimeJIT
 */
/**
 * @begin int64-kernel
 * @summary 64-bit integer parity kernel for RuntimeJIT_GcSafepointInLoop.
 * @topic JIT
 */
int64 JIT_48_RuntimeJIT_GcSaf_Int64Kernel(int64 A, int64 B)
{
	int64 Mask = (A ^ B) + 48L;
	int64 Shifted = (Mask >> 2) | (Mask << 1);
	return Shifted;
}
bool Run_JIT_48_RuntimeJIT_GcSaf_Int64() { return JIT_48_RuntimeJIT_GcSaf_Int64Kernel(58L, 51L) != 0L; }
/** @end */
/**
 * @begin float64-kernel
 * @summary IEEE-754 double parity kernel for RuntimeJIT_GcSafepointInLoop.
 * @topic JIT
 */
float64 JIT_48_RuntimeJIT_GcSaf_FloatKernel(float64 X, float64 Y)
{
	float64 Sum = (X * 1.5) - (Y * 0.25) + 48.0;
	return Sum;
}
bool Run_JIT_48_RuntimeJIT_GcSaf_Float() { return Math::IsNearlyEqual(JIT_48_RuntimeJIT_GcSaf_FloatKernel(4.0, 8.0), 52.0); }
/** @end */
/**
 * @begin branch-loop
 * @summary Branching loop parity kernel for RuntimeJIT_GcSafepointInLoop.
 * @topic JIT
 */
int32 JIT_48_RuntimeJIT_GcSaf_BranchLoop(int32 N)
{
	int32 Acc = 48;
	for (int32 I = 0; I < N; ++I)
	{
		Acc += ((I & 1) == 0) ? (I * 2) : (-I);
	}
	return Acc;
}
bool Run_JIT_48_RuntimeJIT_GcSaf_Loop() { return JIT_48_RuntimeJIT_GcSaf_BranchLoop(10) == 63; }
/** @end */
