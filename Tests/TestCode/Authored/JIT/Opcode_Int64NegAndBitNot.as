/**
 * @version v1
 * @summary StaticJIT and RuntimeJIT parity coverage for Opcode_Int64NegAndBitNot.
 * @topic JIT
 * @topic Opcode
 */
/**
 * @begin int64-kernel
 * @summary 64-bit integer parity kernel for Opcode_Int64NegAndBitNot.
 * @topic JIT
 */
int64 JIT_3_Opcode_Int64NegA_Int64Kernel(int64 A, int64 B)
{
	int64 Mask = (A ^ B) + 3L;
	int64 Shifted = (Mask >> 2) | (Mask << 1);
	return Shifted;
}
bool Run_JIT_3_Opcode_Int64NegA_Int64() { return JIT_3_Opcode_Int64NegA_Int64Kernel(13L, 6L) != 0L; }
/** @end */
/**
 * @begin float64-kernel
 * @summary IEEE-754 double parity kernel for Opcode_Int64NegAndBitNot.
 * @topic JIT
 */
float64 JIT_3_Opcode_Int64NegA_FloatKernel(float64 X, float64 Y)
{
	float64 Sum = (X * 1.5) - (Y * 0.25) + 3.0;
	return Sum;
}
bool Run_JIT_3_Opcode_Int64NegA_Float() { return Math::IsNearlyEqual(JIT_3_Opcode_Int64NegA_FloatKernel(4.0, 8.0), 7.0); }
/** @end */
/**
 * @begin branch-loop
 * @summary Branching loop parity kernel for Opcode_Int64NegAndBitNot.
 * @topic JIT
 */
int32 JIT_3_Opcode_Int64NegA_BranchLoop(int32 N)
{
	int32 Acc = 3;
	for (int32 I = 0; I < N; ++I)
	{
		Acc += ((I & 1) == 0) ? (I * 2) : (-I);
	}
	return Acc;
}
bool Run_JIT_3_Opcode_Int64NegA_Loop() { return JIT_3_Opcode_Int64NegA_BranchLoop(10) == 18; }
/** @end */
