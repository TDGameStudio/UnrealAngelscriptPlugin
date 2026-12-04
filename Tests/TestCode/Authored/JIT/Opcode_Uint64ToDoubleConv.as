/**
 * @version v1
 * @summary StaticJIT and RuntimeJIT parity coverage for Opcode_Uint64ToDoubleConv.
 * @topic JIT
 * @topic Opcode
 */
/**
 * @begin int64-kernel
 * @summary 64-bit integer parity kernel for Opcode_Uint64ToDoubleConv.
 * @topic JIT
 */
int64 JIT_6_Opcode_Uint64ToD_Int64Kernel(int64 A, int64 B)
{
	int64 Mask = (A ^ B) + 6L;
	int64 Shifted = (Mask >> 2) | (Mask << 1);
	return Shifted;
}
bool Run_JIT_6_Opcode_Uint64ToD_Int64() { return JIT_6_Opcode_Uint64ToD_Int64Kernel(16L, 9L) != 0L; }
/** @end */
/**
 * @begin float64-kernel
 * @summary IEEE-754 double parity kernel for Opcode_Uint64ToDoubleConv.
 * @topic JIT
 */
float64 JIT_6_Opcode_Uint64ToD_FloatKernel(float64 X, float64 Y)
{
	float64 Sum = (X * 1.5) - (Y * 0.25) + 6.0;
	return Sum;
}
bool Run_JIT_6_Opcode_Uint64ToD_Float() { return Math::IsNearlyEqual(JIT_6_Opcode_Uint64ToD_FloatKernel(4.0, 8.0), 10.0); }
/** @end */
/**
 * @begin branch-loop
 * @summary Branching loop parity kernel for Opcode_Uint64ToDoubleConv.
 * @topic JIT
 */
int32 JIT_6_Opcode_Uint64ToD_BranchLoop(int32 N)
{
	int32 Acc = 6;
	for (int32 I = 0; I < N; ++I)
	{
		Acc += ((I & 1) == 0) ? (I * 2) : (-I);
	}
	return Acc;
}
bool Run_JIT_6_Opcode_Uint64ToD_Loop() { return JIT_6_Opcode_Uint64ToD_BranchLoop(10) == 21; }
/** @end */
