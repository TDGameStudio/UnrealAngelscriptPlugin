/**
 * @version v1
 * @summary StaticJIT and RuntimeJIT parity coverage for RuntimeJIT_DeoptOnBreakpoint.
 * @topic JIT
 * @topic RuntimeJIT
 */
/**
 * @begin int64-kernel
 * @summary 64-bit integer parity kernel for RuntimeJIT_DeoptOnBreakpoint.
 * @topic JIT
 */
int64 JIT_52_RuntimeJIT_Deopt_Int64Kernel(int64 A, int64 B)
{
	int64 Mask = (A ^ B) + 52L;
	int64 Shifted = (Mask >> 2) | (Mask << 1);
	return Shifted;
}
bool Run_JIT_52_RuntimeJIT_Deopt_Int64() { return JIT_52_RuntimeJIT_Deopt_Int64Kernel(62L, 55L) != 0L; }
/** @end */
/**
 * @begin float64-kernel
 * @summary IEEE-754 double parity kernel for RuntimeJIT_DeoptOnBreakpoint.
 * @topic JIT
 */
float64 JIT_52_RuntimeJIT_Deopt_FloatKernel(float64 X, float64 Y)
{
	float64 Sum = (X * 1.5) - (Y * 0.25) + 52.0;
	return Sum;
}
bool Run_JIT_52_RuntimeJIT_Deopt_Float() { return Math::IsNearlyEqual(JIT_52_RuntimeJIT_Deopt_FloatKernel(4.0, 8.0), 56.0); }
/** @end */
/**
 * @begin branch-loop
 * @summary Branching loop parity kernel for RuntimeJIT_DeoptOnBreakpoint.
 * @topic JIT
 */
int32 JIT_52_RuntimeJIT_Deopt_BranchLoop(int32 N)
{
	int32 Acc = 52;
	for (int32 I = 0; I < N; ++I)
	{
		Acc += ((I & 1) == 0) ? (I * 2) : (-I);
	}
	return Acc;
}
bool Run_JIT_52_RuntimeJIT_Deopt_Loop() { return JIT_52_RuntimeJIT_Deopt_BranchLoop(10) == 67; }
/** @end */
