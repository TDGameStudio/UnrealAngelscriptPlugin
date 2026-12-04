/**
 * @version v1
 * @summary StaticJIT and RuntimeJIT parity coverage for LLVM_O2_LicmPureLoopInvariant.
 * @topic JIT
 * @topic LLVM
 */
/**
 * @begin int64-kernel
 * @summary 64-bit integer parity kernel for LLVM_O2_LicmPureLoopInvariant.
 * @topic JIT
 */
int64 JIT_38_LLVM_O2_LicmPure_Int64Kernel(int64 A, int64 B)
{
	int64 Mask = (A ^ B) + 38L;
	int64 Shifted = (Mask >> 2) | (Mask << 1);
	return Shifted;
}
bool Run_JIT_38_LLVM_O2_LicmPure_Int64() { return JIT_38_LLVM_O2_LicmPure_Int64Kernel(48L, 41L) != 0L; }
/** @end */
/**
 * @begin float64-kernel
 * @summary IEEE-754 double parity kernel for LLVM_O2_LicmPureLoopInvariant.
 * @topic JIT
 */
float64 JIT_38_LLVM_O2_LicmPure_FloatKernel(float64 X, float64 Y)
{
	float64 Sum = (X * 1.5) - (Y * 0.25) + 38.0;
	return Sum;
}
bool Run_JIT_38_LLVM_O2_LicmPure_Float() { return Math::IsNearlyEqual(JIT_38_LLVM_O2_LicmPure_FloatKernel(4.0, 8.0), 42.0); }
/** @end */
/**
 * @begin branch-loop
 * @summary Branching loop parity kernel for LLVM_O2_LicmPureLoopInvariant.
 * @topic JIT
 */
int32 JIT_38_LLVM_O2_LicmPure_BranchLoop(int32 N)
{
	int32 Acc = 38;
	for (int32 I = 0; I < N; ++I)
	{
		Acc += ((I & 1) == 0) ? (I * 2) : (-I);
	}
	return Acc;
}
bool Run_JIT_38_LLVM_O2_LicmPure_Loop() { return JIT_38_LLVM_O2_LicmPure_BranchLoop(10) == 53; }
/** @end */
