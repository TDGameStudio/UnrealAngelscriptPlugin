/**
 * @version v1
 * @summary StaticJIT and RuntimeJIT parity coverage for TypedAST_MixinFreeFunctionCall.
 * @topic JIT
 * @topic TypedAST
 */
/**
 * @begin int64-kernel
 * @summary 64-bit integer parity kernel for TypedAST_MixinFreeFunctionCall.
 * @topic JIT
 */
int64 JIT_33_TypedAST_MixinFr_Int64Kernel(int64 A, int64 B)
{
	int64 Mask = (A ^ B) + 33L;
	int64 Shifted = (Mask >> 2) | (Mask << 1);
	return Shifted;
}
bool Run_JIT_33_TypedAST_MixinFr_Int64() { return JIT_33_TypedAST_MixinFr_Int64Kernel(43L, 36L) != 0L; }
/** @end */
/**
 * @begin float64-kernel
 * @summary IEEE-754 double parity kernel for TypedAST_MixinFreeFunctionCall.
 * @topic JIT
 */
float64 JIT_33_TypedAST_MixinFr_FloatKernel(float64 X, float64 Y)
{
	float64 Sum = (X * 1.5) - (Y * 0.25) + 33.0;
	return Sum;
}
bool Run_JIT_33_TypedAST_MixinFr_Float() { return Math::IsNearlyEqual(JIT_33_TypedAST_MixinFr_FloatKernel(4.0, 8.0), 37.0); }
/** @end */
/**
 * @begin branch-loop
 * @summary Branching loop parity kernel for TypedAST_MixinFreeFunctionCall.
 * @topic JIT
 */
int32 JIT_33_TypedAST_MixinFr_BranchLoop(int32 N)
{
	int32 Acc = 33;
	for (int32 I = 0; I < N; ++I)
	{
		Acc += ((I & 1) == 0) ? (I * 2) : (-I);
	}
	return Acc;
}
bool Run_JIT_33_TypedAST_MixinFr_Loop() { return JIT_33_TypedAST_MixinFr_BranchLoop(10) == 48; }
/** @end */
