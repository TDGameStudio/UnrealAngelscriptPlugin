/**
 * @version v1
 * @summary StaticJIT and RuntimeJIT parity coverage for LLVM_O2_AliasAnalysisNoOverlap.
 * @topic JIT
 * @topic LLVM
 */
/**
 * @begin int64-kernel
 * @summary 64-bit integer parity kernel for LLVM_O2_AliasAnalysisNoOverlap.
 * @topic JIT
 */
int64 JIT_35_LLVM_O2_AliasAna_Int64Kernel(int64 A, int64 B)
{
	int64 Mask = (A ^ B) + 35L;
	int64 Shifted = (Mask >> 2) | (Mask << 1);
	return Shifted;
}
bool Run_JIT_35_LLVM_O2_AliasAna_Int64() { return JIT_35_LLVM_O2_AliasAna_Int64Kernel(45L, 38L) != 0L; }
/** @end */
/**
 * @begin float64-kernel
 * @summary IEEE-754 double parity kernel for LLVM_O2_AliasAnalysisNoOverlap.
 * @topic JIT
 */
float64 JIT_35_LLVM_O2_AliasAna_FloatKernel(float64 X, float64 Y)
{
	float64 Sum = (X * 1.5) - (Y * 0.25) + 35.0;
	return Sum;
}
bool Run_JIT_35_LLVM_O2_AliasAna_Float() { return Math::IsNearlyEqual(JIT_35_LLVM_O2_AliasAna_FloatKernel(4.0, 8.0), 39.0); }
/** @end */
/**
 * @begin branch-loop
 * @summary Branching loop parity kernel for LLVM_O2_AliasAnalysisNoOverlap.
 * @topic JIT
 */
int32 JIT_35_LLVM_O2_AliasAna_BranchLoop(int32 N)
{
	int32 Acc = 35;
	for (int32 I = 0; I < N; ++I)
	{
		Acc += ((I & 1) == 0) ? (I * 2) : (-I);
	}
	return Acc;
}
bool Run_JIT_35_LLVM_O2_AliasAna_Loop() { return JIT_35_LLVM_O2_AliasAna_BranchLoop(10) == 50; }
/** @end */
