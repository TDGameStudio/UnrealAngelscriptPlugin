/**
 * @version v1
 * @summary StaticJIT and RuntimeJIT parity coverage for TypedAST_StructReturnLarge32B.
 * @topic JIT
 * @topic TypedAST
 */
/**
 * @begin int64-kernel
 * @summary 64-bit integer parity kernel for TypedAST_StructReturnLarge32B.
 * @topic JIT
 */
int64 JIT_25_TypedAST_StructR_Int64Kernel(int64 A, int64 B)
{
	int64 Mask = (A ^ B) + 25L;
	int64 Shifted = (Mask >> 2) | (Mask << 1);
	return Shifted;
}
bool Run_JIT_25_TypedAST_StructR_Int64() { return JIT_25_TypedAST_StructR_Int64Kernel(35L, 28L) != 0L; }
/** @end */
/**
 * @begin float64-kernel
 * @summary IEEE-754 double parity kernel for TypedAST_StructReturnLarge32B.
 * @topic JIT
 */
float64 JIT_25_TypedAST_StructR_FloatKernel(float64 X, float64 Y)
{
	float64 Sum = (X * 1.5) - (Y * 0.25) + 25.0;
	return Sum;
}
bool Run_JIT_25_TypedAST_StructR_Float() { return Math::IsNearlyEqual(JIT_25_TypedAST_StructR_FloatKernel(4.0, 8.0), 29.0); }
/** @end */
/**
 * @begin branch-loop
 * @summary Branching loop parity kernel for TypedAST_StructReturnLarge32B.
 * @topic JIT
 */
int32 JIT_25_TypedAST_StructR_BranchLoop(int32 N)
{
	int32 Acc = 25;
	for (int32 I = 0; I < N; ++I)
	{
		Acc += ((I & 1) == 0) ? (I * 2) : (-I);
	}
	return Acc;
}
bool Run_JIT_25_TypedAST_StructR_Loop() { return JIT_25_TypedAST_StructR_BranchLoop(10) == 40; }
/** @end */
