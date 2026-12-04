/**
 * @version v1
 * @summary StaticJIT and RuntimeJIT parity coverage for LLVM_O2_LicmSideEffectBarrier.
 * @topic JIT
 * @topic LLVM
 */
/**
 * @begin int64-kernel
 * @summary 64-bit integer parity kernel for LLVM_O2_LicmSideEffectBarrier.
 * @topic JIT
 */
int64 JIT_39_LLVM_O2_LicmSide_Int64Kernel(int64 A, int64 B)
{
	int64 Mask = (A ^ B) + 39L;
	int64 Shifted = (Mask >> 2) | (Mask << 1);
	return Shifted;
}
bool Run_JIT_39_LLVM_O2_LicmSide_Int64() { return JIT_39_LLVM_O2_LicmSide_Int64Kernel(49L, 42L) != 0L; }
/** @end */
/**
 * @begin float64-kernel
 * @summary IEEE-754 double parity kernel for LLVM_O2_LicmSideEffectBarrier.
 * @topic JIT
 */
float64 JIT_39_LLVM_O2_LicmSide_FloatKernel(float64 X, float64 Y)
{
	float64 Sum = (X * 1.5) - (Y * 0.25) + 39.0;
	return Sum;
}
bool Run_JIT_39_LLVM_O2_LicmSide_Float() { return Math::IsNearlyEqual(JIT_39_LLVM_O2_LicmSide_FloatKernel(4.0, 8.0), 43.0); }
/** @end */
/**
 * @begin branch-loop
 * @summary Branching loop parity kernel for LLVM_O2_LicmSideEffectBarrier.
 * @topic JIT
 */
int32 JIT_39_LLVM_O2_LicmSide_BranchLoop(int32 N)
{
	int32 Acc = 39;
	for (int32 I = 0; I < N; ++I)
	{
		Acc += ((I & 1) == 0) ? (I * 2) : (-I);
	}
	return Acc;
}
bool Run_JIT_39_LLVM_O2_LicmSide_Loop() { return JIT_39_LLVM_O2_LicmSide_BranchLoop(10) == 54; }
/** @end */
