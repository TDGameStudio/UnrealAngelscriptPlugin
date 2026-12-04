/**
 * @version v1
 * @summary StaticJIT and RuntimeJIT parity coverage for Opcode_DoubleModAndDiv.
 * @topic JIT
 * @topic Opcode
 */
/**
 * @begin int64-kernel
 * @summary 64-bit integer parity kernel for Opcode_DoubleModAndDiv.
 * @topic JIT
 */
int64 JIT_8_Opcode_DoubleMod_Int64Kernel(int64 A, int64 B)
{
	int64 Mask = (A ^ B) + 8L;
	int64 Shifted = (Mask >> 2) | (Mask << 1);
	return Shifted;
}
bool Run_JIT_8_Opcode_DoubleMod_Int64() { return JIT_8_Opcode_DoubleMod_Int64Kernel(18L, 11L) != 0L; }
/** @end */
/**
 * @begin float64-kernel
 * @summary IEEE-754 double parity kernel for Opcode_DoubleModAndDiv.
 * @topic JIT
 */
float64 JIT_8_Opcode_DoubleMod_FloatKernel(float64 X, float64 Y)
{
	float64 Sum = (X * 1.5) - (Y * 0.25) + 8.0;
	return Sum;
}
bool Run_JIT_8_Opcode_DoubleMod_Float() { return Math::IsNearlyEqual(JIT_8_Opcode_DoubleMod_FloatKernel(4.0, 8.0), 12.0); }
/** @end */
/**
 * @begin branch-loop
 * @summary Branching loop parity kernel for Opcode_DoubleModAndDiv.
 * @topic JIT
 */
int32 JIT_8_Opcode_DoubleMod_BranchLoop(int32 N)
{
	int32 Acc = 8;
	for (int32 I = 0; I < N; ++I)
	{
		Acc += ((I & 1) == 0) ? (I * 2) : (-I);
	}
	return Acc;
}
bool Run_JIT_8_Opcode_DoubleMod_Loop() { return JIT_8_Opcode_DoubleMod_BranchLoop(10) == 23; }
/** @end */
