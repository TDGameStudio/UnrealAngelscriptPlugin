/**
 * @version v1
 * @summary StaticJIT and RuntimeJIT parity coverage for TypedAST_SwitchSparseInt64.
 * @topic JIT
 * @topic TypedAST
 */
/**
 * @begin int64-kernel
 * @summary 64-bit integer parity kernel for TypedAST_SwitchSparseInt64.
 * @topic JIT
 */
int64 JIT_16_TypedAST_SwitchS_Int64Kernel(int64 A, int64 B)
{
	int64 Mask = (A ^ B) + 16L;
	int64 Shifted = (Mask >> 2) | (Mask << 1);
	return Shifted;
}
bool Run_JIT_16_TypedAST_SwitchS_Int64() { return JIT_16_TypedAST_SwitchS_Int64Kernel(26L, 19L) != 0L; }
/** @end */
/**
 * @begin float64-kernel
 * @summary IEEE-754 double parity kernel for TypedAST_SwitchSparseInt64.
 * @topic JIT
 */
float64 JIT_16_TypedAST_SwitchS_FloatKernel(float64 X, float64 Y)
{
	float64 Sum = (X * 1.5) - (Y * 0.25) + 16.0;
	return Sum;
}
bool Run_JIT_16_TypedAST_SwitchS_Float() { return Math::IsNearlyEqual(JIT_16_TypedAST_SwitchS_FloatKernel(4.0, 8.0), 20.0); }
/** @end */
/**
 * @begin branch-loop
 * @summary Branching loop parity kernel for TypedAST_SwitchSparseInt64.
 * @topic JIT
 */
int32 JIT_16_TypedAST_SwitchS_BranchLoop(int32 N)
{
	int32 Acc = 16;
	for (int32 I = 0; I < N; ++I)
	{
		Acc += ((I & 1) == 0) ? (I * 2) : (-I);
	}
	return Acc;
}
bool Run_JIT_16_TypedAST_SwitchS_Loop() { return JIT_16_TypedAST_SwitchS_BranchLoop(10) == 31; }
/** @end */
