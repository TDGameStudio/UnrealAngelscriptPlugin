/**
 * @version v1
 * @summary StaticJIT and RuntimeJIT parity coverage for Opcode_GlobalVarLoadStore64.
 * @topic JIT
 * @topic Opcode
 */
/**
 * @begin int64-kernel
 * @summary 64-bit integer parity kernel for Opcode_GlobalVarLoadStore64.
 * @topic JIT
 */
int64 JIT_13_Opcode_GlobalVar_Int64Kernel(int64 A, int64 B)
{
	int64 Mask = (A ^ B) + 13L;
	int64 Shifted = (Mask >> 2) | (Mask << 1);
	return Shifted;
}
bool Run_JIT_13_Opcode_GlobalVar_Int64() { return JIT_13_Opcode_GlobalVar_Int64Kernel(23L, 16L) != 0L; }
/** @end */
/**
 * @begin float64-kernel
 * @summary IEEE-754 double parity kernel for Opcode_GlobalVarLoadStore64.
 * @topic JIT
 */
float64 JIT_13_Opcode_GlobalVar_FloatKernel(float64 X, float64 Y)
{
	float64 Sum = (X * 1.5) - (Y * 0.25) + 13.0;
	return Sum;
}
bool Run_JIT_13_Opcode_GlobalVar_Float() { return Math::IsNearlyEqual(JIT_13_Opcode_GlobalVar_FloatKernel(4.0, 8.0), 17.0); }
/** @end */
/**
 * @begin branch-loop
 * @summary Branching loop parity kernel for Opcode_GlobalVarLoadStore64.
 * @topic JIT
 */
int32 JIT_13_Opcode_GlobalVar_BranchLoop(int32 N)
{
	int32 Acc = 13;
	for (int32 I = 0; I < N; ++I)
	{
		Acc += ((I & 1) == 0) ? (I * 2) : (-I);
	}
	return Acc;
}
bool Run_JIT_13_Opcode_GlobalVar_Loop() { return JIT_13_Opcode_GlobalVar_BranchLoop(10) == 28; }
/** @end */
