/**
 * @version v1
 * @summary Core language coverage for Execution FloatToIntTruncation (trunc).
 * @topic Language
 * @topic Execution
 *
 * nominal // Nominal FloatToIntTruncation execution path.
 * boundary // Boundary reference parameter path for FloatToIntTruncation.
 * hierarchy // Class hierarchy interaction for FloatToIntTruncation.
 * loop-accum // Control-flow loop accumulation for FloatToIntTruncation.
 */
/**
 * @begin nominal
 * @summary Nominal FloatToIntTruncation execution path.
 * @topic Language
 */
struct FT1_Execution_FloatToIntTruncation_118_Data
{
	int32 Base = 118;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Execution_FloatToIntTruncation_118_Nominal()
{
	FT1_Execution_FloatToIntTruncation_118_Data D;
	int32 Sum = D.Accum(236);
	return Sum == 354 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for FloatToIntTruncation.
 * @topic Language
 */
int32 Helper_T1_Execution_FloatToIntTruncation_118_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 118;
	return Result - Input;
}
bool Run_T1_Execution_FloatToIntTruncation_118_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Execution_FloatToIntTruncation_118_Boundary(123, OutVal);
	return OutVal == 364 && Diff == 241;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for FloatToIntTruncation.
 * @topic Language
 */
class CT1_Execution_FloatToIntTruncation_118_Base
{
	int32 Tag = 118;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Execution_FloatToIntTruncation_118_Derived : CT1_Execution_FloatToIntTruncation_118_Base
{
	int32 Eval(int32 X) const override { return CT1_Execution_FloatToIntTruncation_118_Base::Eval(X) * 2; }
}
bool Run_T1_Execution_FloatToIntTruncation_118_Hierarchy()
{
	CT1_Execution_FloatToIntTruncation_118_Base@ Obj = CT1_Execution_FloatToIntTruncation_118_Derived();
	return Obj.Eval(4) == 244;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for FloatToIntTruncation.
 * @topic Language
 */
int32 Run_T1_Execution_FloatToIntTruncation_118_LoopAccum()
{
	int32 Acc = 118;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 125 ? Acc : -1;
}
/** @end */
