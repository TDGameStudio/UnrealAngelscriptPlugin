/**
 * @version v1
 * @summary StaticJIT and RuntimeJIT parity coverage for StaticJIT_ExecutionHashDeterminism.
 * @topic JIT
 * @topic StaticJIT
 */
/**
 * @begin int64-kernel
 * @summary 64-bit integer parity kernel for StaticJIT_ExecutionHashDeterminism.
 * @topic JIT
 */
int64 JIT_58_StaticJIT_Execut_Int64Kernel(int64 A, int64 B)
{
	int64 Mask = (A ^ B) + 58L;
	int64 Shifted = (Mask >> 2) | (Mask << 1);
	return Shifted;
}
bool Run_JIT_58_StaticJIT_Execut_Int64() { return JIT_58_StaticJIT_Execut_Int64Kernel(68L, 61L) != 0L; }
/** @end */
/**
 * @begin float64-kernel
 * @summary IEEE-754 double parity kernel for StaticJIT_ExecutionHashDeterminism.
 * @topic JIT
 */
float64 JIT_58_StaticJIT_Execut_FloatKernel(float64 X, float64 Y)
{
	float64 Sum = (X * 1.5) - (Y * 0.25) + 58.0;
	return Sum;
}
bool Run_JIT_58_StaticJIT_Execut_Float() { return Math::IsNearlyEqual(JIT_58_StaticJIT_Execut_FloatKernel(4.0, 8.0), 62.0); }
/** @end */
/**
 * @begin branch-loop
 * @summary Branching loop parity kernel for StaticJIT_ExecutionHashDeterminism.
 * @topic JIT
 */
int32 JIT_58_StaticJIT_Execut_BranchLoop(int32 N)
{
	int32 Acc = 58;
	for (int32 I = 0; I < N; ++I)
	{
		Acc += ((I & 1) == 0) ? (I * 2) : (-I);
	}
	return Acc;
}
bool Run_JIT_58_StaticJIT_Execut_Loop() { return JIT_58_StaticJIT_Execut_BranchLoop(10) == 73; }
/** @end */
