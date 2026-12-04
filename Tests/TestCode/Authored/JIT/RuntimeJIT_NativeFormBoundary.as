/**
 * @version v1
 * @summary StaticJIT and RuntimeJIT parity coverage for RuntimeJIT_NativeFormBoundary.
 * @topic JIT
 * @topic RuntimeJIT
 */
/**
 * @begin int64-kernel
 * @summary 64-bit integer parity kernel for RuntimeJIT_NativeFormBoundary.
 * @topic JIT
 */
int64 JIT_51_RuntimeJIT_Nativ_Int64Kernel(int64 A, int64 B)
{
	int64 Mask = (A ^ B) + 51L;
	int64 Shifted = (Mask >> 2) | (Mask << 1);
	return Shifted;
}
bool Run_JIT_51_RuntimeJIT_Nativ_Int64() { return JIT_51_RuntimeJIT_Nativ_Int64Kernel(61L, 54L) != 0L; }
/** @end */
/**
 * @begin float64-kernel
 * @summary IEEE-754 double parity kernel for RuntimeJIT_NativeFormBoundary.
 * @topic JIT
 */
float64 JIT_51_RuntimeJIT_Nativ_FloatKernel(float64 X, float64 Y)
{
	float64 Sum = (X * 1.5) - (Y * 0.25) + 51.0;
	return Sum;
}
bool Run_JIT_51_RuntimeJIT_Nativ_Float() { return Math::IsNearlyEqual(JIT_51_RuntimeJIT_Nativ_FloatKernel(4.0, 8.0), 55.0); }
/** @end */
/**
 * @begin branch-loop
 * @summary Branching loop parity kernel for RuntimeJIT_NativeFormBoundary.
 * @topic JIT
 */
int32 JIT_51_RuntimeJIT_Nativ_BranchLoop(int32 N)
{
	int32 Acc = 51;
	for (int32 I = 0; I < N; ++I)
	{
		Acc += ((I & 1) == 0) ? (I * 2) : (-I);
	}
	return Acc;
}
bool Run_JIT_51_RuntimeJIT_Nativ_Loop() { return JIT_51_RuntimeJIT_Nativ_BranchLoop(10) == 66; }
/** @end */
