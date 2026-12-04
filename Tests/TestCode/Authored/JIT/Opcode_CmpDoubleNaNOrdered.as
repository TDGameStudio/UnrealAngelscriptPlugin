/**
 * @version v1
 * @summary StaticJIT and RuntimeJIT parity coverage for Opcode_CmpDoubleNaNOrdered.
 * @topic JIT
 * @topic Opcode
 */
/**
 * @begin int64-kernel
 * @summary 64-bit integer parity kernel for Opcode_CmpDoubleNaNOrdered.
 * @topic JIT
 */
int64 JIT_12_Opcode_CmpDouble_Int64Kernel(int64 A, int64 B)
{
	int64 Mask = (A ^ B) + 12L;
	int64 Shifted = (Mask >> 2) | (Mask << 1);
	return Shifted;
}
bool Run_JIT_12_Opcode_CmpDouble_Int64() { return JIT_12_Opcode_CmpDouble_Int64Kernel(22L, 15L) != 0L; }
/** @end */
/**
 * @begin float64-kernel
 * @summary IEEE-754 double parity kernel for Opcode_CmpDoubleNaNOrdered.
 * @topic JIT
 */
float64 JIT_12_Opcode_CmpDouble_FloatKernel(float64 X, float64 Y)
{
	float64 Sum = (X * 1.5) - (Y * 0.25) + 12.0;
	return Sum;
}
bool Run_JIT_12_Opcode_CmpDouble_Float() { return Math::IsNearlyEqual(JIT_12_Opcode_CmpDouble_FloatKernel(4.0, 8.0), 16.0); }
/** @end */
/**
 * @begin branch-loop
 * @summary Branching loop parity kernel for Opcode_CmpDoubleNaNOrdered.
 * @topic JIT
 */
int32 JIT_12_Opcode_CmpDouble_BranchLoop(int32 N)
{
	int32 Acc = 12;
	for (int32 I = 0; I < N; ++I)
	{
		Acc += ((I & 1) == 0) ? (I * 2) : (-I);
	}
	return Acc;
}
bool Run_JIT_12_Opcode_CmpDouble_Loop() { return JIT_12_Opcode_CmpDouble_BranchLoop(10) == 27; }
/** @end */
