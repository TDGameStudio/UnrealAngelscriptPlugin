/**
 * @version v1
 * @summary StaticJIT and RuntimeJIT parity coverage for Opcode_Uint8Uint16ZeroExtend.
 * @topic JIT
 * @topic Opcode
 */
/**
 * @begin int64-kernel
 * @summary 64-bit integer parity kernel for Opcode_Uint8Uint16ZeroExtend.
 * @topic JIT
 */
int64 JIT_2_Opcode_Uint8Uint_Int64Kernel(int64 A, int64 B)
{
	int64 Mask = (A ^ B) + 2L;
	int64 Shifted = (Mask >> 2) | (Mask << 1);
	return Shifted;
}
bool Run_JIT_2_Opcode_Uint8Uint_Int64() { return JIT_2_Opcode_Uint8Uint_Int64Kernel(12L, 5L) != 0L; }
/** @end */
/**
 * @begin float64-kernel
 * @summary IEEE-754 double parity kernel for Opcode_Uint8Uint16ZeroExtend.
 * @topic JIT
 */
float64 JIT_2_Opcode_Uint8Uint_FloatKernel(float64 X, float64 Y)
{
	float64 Sum = (X * 1.5) - (Y * 0.25) + 2.0;
	return Sum;
}
bool Run_JIT_2_Opcode_Uint8Uint_Float() { return Math::IsNearlyEqual(JIT_2_Opcode_Uint8Uint_FloatKernel(4.0, 8.0), 6.0); }
/** @end */
/**
 * @begin branch-loop
 * @summary Branching loop parity kernel for Opcode_Uint8Uint16ZeroExtend.
 * @topic JIT
 */
int32 JIT_2_Opcode_Uint8Uint_BranchLoop(int32 N)
{
	int32 Acc = 2;
	for (int32 I = 0; I < N; ++I)
	{
		Acc += ((I & 1) == 0) ? (I * 2) : (-I);
	}
	return Acc;
}
bool Run_JIT_2_Opcode_Uint8Uint_Loop() { return JIT_2_Opcode_Uint8Uint_BranchLoop(10) == 17; }
/** @end */
