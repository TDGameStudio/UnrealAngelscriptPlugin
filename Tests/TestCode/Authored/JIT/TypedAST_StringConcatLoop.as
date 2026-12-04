/**
 * @version v1
 * @summary StaticJIT and RuntimeJIT parity coverage for TypedAST_StringConcatLoop.
 * @topic JIT
 * @topic TypedAST
 */
/**
 * @begin int64-kernel
 * @summary 64-bit integer parity kernel for TypedAST_StringConcatLoop.
 * @topic JIT
 */
int64 JIT_31_TypedAST_StringC_Int64Kernel(int64 A, int64 B)
{
	int64 Mask = (A ^ B) + 31L;
	int64 Shifted = (Mask >> 2) | (Mask << 1);
	return Shifted;
}
bool Run_JIT_31_TypedAST_StringC_Int64() { return JIT_31_TypedAST_StringC_Int64Kernel(41L, 34L) != 0L; }
/** @end */
/**
 * @begin float64-kernel
 * @summary IEEE-754 double parity kernel for TypedAST_StringConcatLoop.
 * @topic JIT
 */
float64 JIT_31_TypedAST_StringC_FloatKernel(float64 X, float64 Y)
{
	float64 Sum = (X * 1.5) - (Y * 0.25) + 31.0;
	return Sum;
}
bool Run_JIT_31_TypedAST_StringC_Float() { return Math::IsNearlyEqual(JIT_31_TypedAST_StringC_FloatKernel(4.0, 8.0), 35.0); }
/** @end */
/**
 * @begin branch-loop
 * @summary Branching loop parity kernel for TypedAST_StringConcatLoop.
 * @topic JIT
 */
int32 JIT_31_TypedAST_StringC_BranchLoop(int32 N)
{
	int32 Acc = 31;
	for (int32 I = 0; I < N; ++I)
	{
		Acc += ((I & 1) == 0) ? (I * 2) : (-I);
	}
	return Acc;
}
bool Run_JIT_31_TypedAST_StringC_Loop() { return JIT_31_TypedAST_StringC_BranchLoop(10) == 46; }
/** @end */
