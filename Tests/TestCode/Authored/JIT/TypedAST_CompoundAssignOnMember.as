/**
 * @version v1
 * @summary StaticJIT and RuntimeJIT parity coverage for TypedAST_CompoundAssignOnMember.
 * @topic JIT
 * @topic TypedAST
 */
/**
 * @begin int64-kernel
 * @summary 64-bit integer parity kernel for TypedAST_CompoundAssignOnMember.
 * @topic JIT
 */
int64 JIT_20_TypedAST_Compoun_Int64Kernel(int64 A, int64 B)
{
	int64 Mask = (A ^ B) + 20L;
	int64 Shifted = (Mask >> 2) | (Mask << 1);
	return Shifted;
}
bool Run_JIT_20_TypedAST_Compoun_Int64() { return JIT_20_TypedAST_Compoun_Int64Kernel(30L, 23L) != 0L; }
/** @end */
/**
 * @begin float64-kernel
 * @summary IEEE-754 double parity kernel for TypedAST_CompoundAssignOnMember.
 * @topic JIT
 */
float64 JIT_20_TypedAST_Compoun_FloatKernel(float64 X, float64 Y)
{
	float64 Sum = (X * 1.5) - (Y * 0.25) + 20.0;
	return Sum;
}
bool Run_JIT_20_TypedAST_Compoun_Float() { return Math::IsNearlyEqual(JIT_20_TypedAST_Compoun_FloatKernel(4.0, 8.0), 24.0); }
/** @end */
/**
 * @begin branch-loop
 * @summary Branching loop parity kernel for TypedAST_CompoundAssignOnMember.
 * @topic JIT
 */
int32 JIT_20_TypedAST_Compoun_BranchLoop(int32 N)
{
	int32 Acc = 20;
	for (int32 I = 0; I < N; ++I)
	{
		Acc += ((I & 1) == 0) ? (I * 2) : (-I);
	}
	return Acc;
}
bool Run_JIT_20_TypedAST_Compoun_Loop() { return JIT_20_TypedAST_Compoun_BranchLoop(10) == 35; }
/** @end */
