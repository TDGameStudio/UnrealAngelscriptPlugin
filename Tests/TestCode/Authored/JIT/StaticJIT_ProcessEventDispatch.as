/**
 * @version v1
 * @summary StaticJIT and RuntimeJIT parity coverage for StaticJIT_ProcessEventDispatch.
 * @topic JIT
 * @topic StaticJIT
 */
/**
 * @begin int64-kernel
 * @summary 64-bit integer parity kernel for StaticJIT_ProcessEventDispatch.
 * @topic JIT
 */
int64 JIT_53_StaticJIT_Proces_Int64Kernel(int64 A, int64 B)
{
	int64 Mask = (A ^ B) + 53L;
	int64 Shifted = (Mask >> 2) | (Mask << 1);
	return Shifted;
}
bool Run_JIT_53_StaticJIT_Proces_Int64() { return JIT_53_StaticJIT_Proces_Int64Kernel(63L, 56L) != 0L; }
/** @end */
/**
 * @begin float64-kernel
 * @summary IEEE-754 double parity kernel for StaticJIT_ProcessEventDispatch.
 * @topic JIT
 */
float64 JIT_53_StaticJIT_Proces_FloatKernel(float64 X, float64 Y)
{
	float64 Sum = (X * 1.5) - (Y * 0.25) + 53.0;
	return Sum;
}
bool Run_JIT_53_StaticJIT_Proces_Float() { return Math::IsNearlyEqual(JIT_53_StaticJIT_Proces_FloatKernel(4.0, 8.0), 57.0); }
/** @end */
/**
 * @begin branch-loop
 * @summary Branching loop parity kernel for StaticJIT_ProcessEventDispatch.
 * @topic JIT
 */
int32 JIT_53_StaticJIT_Proces_BranchLoop(int32 N)
{
	int32 Acc = 53;
	for (int32 I = 0; I < N; ++I)
	{
		Acc += ((I & 1) == 0) ? (I * 2) : (-I);
	}
	return Acc;
}
bool Run_JIT_53_StaticJIT_Proces_Loop() { return JIT_53_StaticJIT_Proces_BranchLoop(10) == 68; }
/** @end */
