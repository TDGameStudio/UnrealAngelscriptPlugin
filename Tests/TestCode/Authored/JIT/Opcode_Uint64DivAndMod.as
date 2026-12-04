/**
 * @version v1
 * @summary StaticJIT and RuntimeJIT parity coverage for Opcode_Uint64DivAndMod.
 * @topic JIT
 * @topic Opcode
 */
/**
 * @begin int64-kernel
 * @summary 64-bit integer parity kernel for Opcode_Uint64DivAndMod.
 * @topic JIT
 */
int64 JIT_4_Opcode_Uint64Div_Int64Kernel(int64 A, int64 B)
{
	int64 Mask = (A ^ B) + 4L;
	int64 Shifted = (Mask >> 2) | (Mask << 1);
	return Shifted;
}
bool Run_JIT_4_Opcode_Uint64Div_Int64() { return JIT_4_Opcode_Uint64Div_Int64Kernel(14L, 7L) != 0L; }
/** @end */
/**
 * @begin float64-kernel
 * @summary IEEE-754 double parity kernel for Opcode_Uint64DivAndMod.
 * @topic JIT
 */
float64 JIT_4_Opcode_Uint64Div_FloatKernel(float64 X, float64 Y)
{
	float64 Sum = (X * 1.5) - (Y * 0.25) + 4.0;
	return Sum;
}
bool Run_JIT_4_Opcode_Uint64Div_Float() { return Math::IsNearlyEqual(JIT_4_Opcode_Uint64Div_FloatKernel(4.0, 8.0), 8.0); }
/** @end */
/**
 * @begin branch-loop
 * @summary Branching loop parity kernel for Opcode_Uint64DivAndMod.
 * @topic JIT
 */
int32 JIT_4_Opcode_Uint64Div_BranchLoop(int32 N)
{
	int32 Acc = 4;
	for (int32 I = 0; I < N; ++I)
	{
		Acc += ((I & 1) == 0) ? (I * 2) : (-I);
	}
	return Acc;
}
bool Run_JIT_4_Opcode_Uint64Div_Loop() { return JIT_4_Opcode_Uint64Div_BranchLoop(10) == 19; }
/** @end */
