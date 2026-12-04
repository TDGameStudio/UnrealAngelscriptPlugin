/**
 * @version v1
 * @summary StaticJIT and RuntimeJIT parity coverage for LLVM_O2_IntegerOverflowWrap.
 * @topic JIT
 * @topic LLVM
 */
/**
 * @begin int64-kernel
 * @summary 64-bit integer parity kernel for LLVM_O2_IntegerOverflowWrap.
 * @topic JIT
 */
int64 JIT_43_LLVM_O2_IntegerO_Int64Kernel(int64 A, int64 B)
{
	int64 Mask = (A ^ B) + 43L;
	int64 Shifted = (Mask >> 2) | (Mask << 1);
	return Shifted;
}
bool Run_JIT_43_LLVM_O2_IntegerO_Int64() { return JIT_43_LLVM_O2_IntegerO_Int64Kernel(53L, 46L) != 0L; }
/** @end */
/**
 * @begin float64-kernel
 * @summary IEEE-754 double parity kernel for LLVM_O2_IntegerOverflowWrap.
 * @topic JIT
 */
float64 JIT_43_LLVM_O2_IntegerO_FloatKernel(float64 X, float64 Y)
{
	float64 Sum = (X * 1.5) - (Y * 0.25) + 43.0;
	return Sum;
}
bool Run_JIT_43_LLVM_O2_IntegerO_Float() { return Math::IsNearlyEqual(JIT_43_LLVM_O2_IntegerO_FloatKernel(4.0, 8.0), 47.0); }
/** @end */
/**
 * @begin branch-loop
 * @summary Branching loop parity kernel for LLVM_O2_IntegerOverflowWrap.
 * @topic JIT
 */
int32 JIT_43_LLVM_O2_IntegerO_BranchLoop(int32 N)
{
	int32 Acc = 43;
	for (int32 I = 0; I < N; ++I)
	{
		Acc += ((I & 1) == 0) ? (I * 2) : (-I);
	}
	return Acc;
}
bool Run_JIT_43_LLVM_O2_IntegerO_Loop() { return JIT_43_LLVM_O2_IntegerO_BranchLoop(10) == 58; }
/** @end */
