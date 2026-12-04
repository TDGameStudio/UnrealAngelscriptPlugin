/**
 * @version v1
 * @summary StaticJIT and RuntimeJIT parity coverage for StaticJIT_BlueprintOverrideDispatch.
 * @topic JIT
 * @topic StaticJIT
 */
/**
 * @begin int64-kernel
 * @summary 64-bit integer parity kernel for StaticJIT_BlueprintOverrideDispatch.
 * @topic JIT
 */
int64 JIT_56_StaticJIT_Bluepr_Int64Kernel(int64 A, int64 B)
{
	int64 Mask = (A ^ B) + 56L;
	int64 Shifted = (Mask >> 2) | (Mask << 1);
	return Shifted;
}
bool Run_JIT_56_StaticJIT_Bluepr_Int64() { return JIT_56_StaticJIT_Bluepr_Int64Kernel(66L, 59L) != 0L; }
/** @end */
/**
 * @begin float64-kernel
 * @summary IEEE-754 double parity kernel for StaticJIT_BlueprintOverrideDispatch.
 * @topic JIT
 */
float64 JIT_56_StaticJIT_Bluepr_FloatKernel(float64 X, float64 Y)
{
	float64 Sum = (X * 1.5) - (Y * 0.25) + 56.0;
	return Sum;
}
bool Run_JIT_56_StaticJIT_Bluepr_Float() { return Math::IsNearlyEqual(JIT_56_StaticJIT_Bluepr_FloatKernel(4.0, 8.0), 60.0); }
/** @end */
/**
 * @begin branch-loop
 * @summary Branching loop parity kernel for StaticJIT_BlueprintOverrideDispatch.
 * @topic JIT
 */
int32 JIT_56_StaticJIT_Bluepr_BranchLoop(int32 N)
{
	int32 Acc = 56;
	for (int32 I = 0; I < N; ++I)
	{
		Acc += ((I & 1) == 0) ? (I * 2) : (-I);
	}
	return Acc;
}
bool Run_JIT_56_StaticJIT_Bluepr_Loop() { return JIT_56_StaticJIT_Bluepr_BranchLoop(10) == 71; }
/** @end */
