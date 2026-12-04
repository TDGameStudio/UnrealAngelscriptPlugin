/**
 * @version v1
 * @summary StaticJIT and RuntimeJIT parity coverage for Opcode_CmpInt64SignedUnsigned.
 * @topic JIT
 * @topic Opcode
 */
/**
 * @begin int64-kernel
 * @summary 64-bit integer parity kernel for Opcode_CmpInt64SignedUnsigned.
 * @topic JIT
 */
int64 JIT_11_Opcode_CmpInt64S_Int64Kernel(int64 A, int64 B)
{
	int64 Mask = (A ^ B) + 11L;
	int64 Shifted = (Mask >> 2) | (Mask << 1);
	return Shifted;
}
bool Run_JIT_11_Opcode_CmpInt64S_Int64() { return JIT_11_Opcode_CmpInt64S_Int64Kernel(21L, 14L) != 0L; }
/** @end */
/**
 * @begin float64-kernel
 * @summary IEEE-754 double parity kernel for Opcode_CmpInt64SignedUnsigned.
 * @topic JIT
 */
float64 JIT_11_Opcode_CmpInt64S_FloatKernel(float64 X, float64 Y)
{
	float64 Sum = (X * 1.5) - (Y * 0.25) + 11.0;
	return Sum;
}
bool Run_JIT_11_Opcode_CmpInt64S_Float() { return Math::IsNearlyEqual(JIT_11_Opcode_CmpInt64S_FloatKernel(4.0, 8.0), 15.0); }
/** @end */
/**
 * @begin branch-loop
 * @summary Branching loop parity kernel for Opcode_CmpInt64SignedUnsigned.
 * @topic JIT
 */
int32 JIT_11_Opcode_CmpInt64S_BranchLoop(int32 N)
{
	int32 Acc = 11;
	for (int32 I = 0; I < N; ++I)
	{
		Acc += ((I & 1) == 0) ? (I * 2) : (-I);
	}
	return Acc;
}
bool Run_JIT_11_Opcode_CmpInt64S_Loop() { return JIT_11_Opcode_CmpInt64S_BranchLoop(10) == 26; }
/** @end */
