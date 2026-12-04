/**
 * @version v1
 * @summary StaticJIT and RuntimeJIT parity coverage for TypedAST_OptionalSetReset.
 * @topic JIT
 * @topic TypedAST
 */
/**
 * @begin int64-kernel
 * @summary 64-bit integer parity kernel for TypedAST_OptionalSetReset.
 * @topic JIT
 */
int64 JIT_30_TypedAST_Optiona_Int64Kernel(int64 A, int64 B)
{
	int64 Mask = (A ^ B) + 30L;
	int64 Shifted = (Mask >> 2) | (Mask << 1);
	return Shifted;
}
bool Run_JIT_30_TypedAST_Optiona_Int64() { return JIT_30_TypedAST_Optiona_Int64Kernel(40L, 33L) != 0L; }
/** @end */
/**
 * @begin float64-kernel
 * @summary IEEE-754 double parity kernel for TypedAST_OptionalSetReset.
 * @topic JIT
 */
float64 JIT_30_TypedAST_Optiona_FloatKernel(float64 X, float64 Y)
{
	float64 Sum = (X * 1.5) - (Y * 0.25) + 30.0;
	return Sum;
}
bool Run_JIT_30_TypedAST_Optiona_Float() { return Math::IsNearlyEqual(JIT_30_TypedAST_Optiona_FloatKernel(4.0, 8.0), 34.0); }
/** @end */
/**
 * @begin branch-loop
 * @summary Branching loop parity kernel for TypedAST_OptionalSetReset.
 * @topic JIT
 */
int32 JIT_30_TypedAST_Optiona_BranchLoop(int32 N)
{
	int32 Acc = 30;
	for (int32 I = 0; I < N; ++I)
	{
		Acc += ((I & 1) == 0) ? (I * 2) : (-I);
	}
	return Acc;
}
bool Run_JIT_30_TypedAST_Optiona_Loop() { return JIT_30_TypedAST_Optiona_BranchLoop(10) == 45; }
/** @end */
