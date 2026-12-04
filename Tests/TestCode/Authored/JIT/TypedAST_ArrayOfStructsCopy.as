/**
 * @version v1
 * @summary StaticJIT and RuntimeJIT parity coverage for TypedAST_ArrayOfStructsCopy.
 * @topic JIT
 * @topic TypedAST
 */
/**
 * @begin int64-kernel
 * @summary 64-bit integer parity kernel for TypedAST_ArrayOfStructsCopy.
 * @topic JIT
 */
int64 JIT_27_TypedAST_ArrayOf_Int64Kernel(int64 A, int64 B)
{
	int64 Mask = (A ^ B) + 27L;
	int64 Shifted = (Mask >> 2) | (Mask << 1);
	return Shifted;
}
bool Run_JIT_27_TypedAST_ArrayOf_Int64() { return JIT_27_TypedAST_ArrayOf_Int64Kernel(37L, 30L) != 0L; }
/** @end */
/**
 * @begin float64-kernel
 * @summary IEEE-754 double parity kernel for TypedAST_ArrayOfStructsCopy.
 * @topic JIT
 */
float64 JIT_27_TypedAST_ArrayOf_FloatKernel(float64 X, float64 Y)
{
	float64 Sum = (X * 1.5) - (Y * 0.25) + 27.0;
	return Sum;
}
bool Run_JIT_27_TypedAST_ArrayOf_Float() { return Math::IsNearlyEqual(JIT_27_TypedAST_ArrayOf_FloatKernel(4.0, 8.0), 31.0); }
/** @end */
/**
 * @begin branch-loop
 * @summary Branching loop parity kernel for TypedAST_ArrayOfStructsCopy.
 * @topic JIT
 */
int32 JIT_27_TypedAST_ArrayOf_BranchLoop(int32 N)
{
	int32 Acc = 27;
	for (int32 I = 0; I < N; ++I)
	{
		Acc += ((I & 1) == 0) ? (I * 2) : (-I);
	}
	return Acc;
}
bool Run_JIT_27_TypedAST_ArrayOf_Loop() { return JIT_27_TypedAST_ArrayOf_BranchLoop(10) == 42; }
/** @end */
