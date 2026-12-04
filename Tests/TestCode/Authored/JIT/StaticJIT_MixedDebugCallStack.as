/**
 * @version v1
 * @summary StaticJIT and RuntimeJIT parity coverage for StaticJIT_MixedDebugCallStack.
 * @topic JIT
 * @topic StaticJIT
 */
/**
 * @begin int64-kernel
 * @summary 64-bit integer parity kernel for StaticJIT_MixedDebugCallStack.
 * @topic JIT
 */
int64 JIT_57_StaticJIT_MixedD_Int64Kernel(int64 A, int64 B)
{
	int64 Mask = (A ^ B) + 57L;
	int64 Shifted = (Mask >> 2) | (Mask << 1);
	return Shifted;
}
bool Run_JIT_57_StaticJIT_MixedD_Int64() { return JIT_57_StaticJIT_MixedD_Int64Kernel(67L, 60L) != 0L; }
/** @end */
/**
 * @begin float64-kernel
 * @summary IEEE-754 double parity kernel for StaticJIT_MixedDebugCallStack.
 * @topic JIT
 */
float64 JIT_57_StaticJIT_MixedD_FloatKernel(float64 X, float64 Y)
{
	float64 Sum = (X * 1.5) - (Y * 0.25) + 57.0;
	return Sum;
}
bool Run_JIT_57_StaticJIT_MixedD_Float() { return Math::IsNearlyEqual(JIT_57_StaticJIT_MixedD_FloatKernel(4.0, 8.0), 61.0); }
/** @end */
/**
 * @begin branch-loop
 * @summary Branching loop parity kernel for StaticJIT_MixedDebugCallStack.
 * @topic JIT
 */
int32 JIT_57_StaticJIT_MixedD_BranchLoop(int32 N)
{
	int32 Acc = 57;
	for (int32 I = 0; I < N; ++I)
	{
		Acc += ((I & 1) == 0) ? (I * 2) : (-I);
	}
	return Acc;
}
bool Run_JIT_57_StaticJIT_MixedD_Loop() { return JIT_57_StaticJIT_MixedD_BranchLoop(10) == 72; }
/** @end */
