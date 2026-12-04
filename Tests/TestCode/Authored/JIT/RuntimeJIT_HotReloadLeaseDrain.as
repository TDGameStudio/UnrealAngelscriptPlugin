/**
 * @version v1
 * @summary StaticJIT and RuntimeJIT parity coverage for RuntimeJIT_HotReloadLeaseDrain.
 * @topic JIT
 * @topic RuntimeJIT
 */
/**
 * @begin int64-kernel
 * @summary 64-bit integer parity kernel for RuntimeJIT_HotReloadLeaseDrain.
 * @topic JIT
 */
int64 JIT_49_RuntimeJIT_HotRe_Int64Kernel(int64 A, int64 B)
{
	int64 Mask = (A ^ B) + 49L;
	int64 Shifted = (Mask >> 2) | (Mask << 1);
	return Shifted;
}
bool Run_JIT_49_RuntimeJIT_HotRe_Int64() { return JIT_49_RuntimeJIT_HotRe_Int64Kernel(59L, 52L) != 0L; }
/** @end */
/**
 * @begin float64-kernel
 * @summary IEEE-754 double parity kernel for RuntimeJIT_HotReloadLeaseDrain.
 * @topic JIT
 */
float64 JIT_49_RuntimeJIT_HotRe_FloatKernel(float64 X, float64 Y)
{
	float64 Sum = (X * 1.5) - (Y * 0.25) + 49.0;
	return Sum;
}
bool Run_JIT_49_RuntimeJIT_HotRe_Float() { return Math::IsNearlyEqual(JIT_49_RuntimeJIT_HotRe_FloatKernel(4.0, 8.0), 53.0); }
/** @end */
/**
 * @begin branch-loop
 * @summary Branching loop parity kernel for RuntimeJIT_HotReloadLeaseDrain.
 * @topic JIT
 */
int32 JIT_49_RuntimeJIT_HotRe_BranchLoop(int32 N)
{
	int32 Acc = 49;
	for (int32 I = 0; I < N; ++I)
	{
		Acc += ((I & 1) == 0) ? (I * 2) : (-I);
	}
	return Acc;
}
bool Run_JIT_49_RuntimeJIT_HotRe_Loop() { return JIT_49_RuntimeJIT_HotRe_BranchLoop(10) == 64; }
/** @end */
