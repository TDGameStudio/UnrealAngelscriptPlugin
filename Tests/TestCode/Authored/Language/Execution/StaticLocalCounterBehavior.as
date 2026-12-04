/**
 * @version v1
 * @summary Core language coverage for Execution StaticLocalCounterBehavior (local).
 * @topic Language
 * @topic Execution
 *
 * nominal // Nominal StaticLocalCounterBehavior execution path.
 * boundary // Boundary reference parameter path for StaticLocalCounterBehavior.
 * hierarchy // Class hierarchy interaction for StaticLocalCounterBehavior.
 * loop-accum // Control-flow loop accumulation for StaticLocalCounterBehavior.
 */
/**
 * @begin nominal
 * @summary Nominal StaticLocalCounterBehavior execution path.
 * @topic Language
 */
struct FT1_Execution_StaticLocalCounterBehavior_124_Data
{
	int32 Base = 124;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Execution_StaticLocalCounterBehavior_124_Nominal()
{
	FT1_Execution_StaticLocalCounterBehavior_124_Data D;
	int32 Sum = D.Accum(248);
	return Sum == 372 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for StaticLocalCounterBehavior.
 * @topic Language
 */
int32 Helper_T1_Execution_StaticLocalCounterBehavior_124_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 124;
	return Result - Input;
}
bool Run_T1_Execution_StaticLocalCounterBehavior_124_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Execution_StaticLocalCounterBehavior_124_Boundary(129, OutVal);
	return OutVal == 382 && Diff == 253;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for StaticLocalCounterBehavior.
 * @topic Language
 */
class CT1_Execution_StaticLocalCounterBehavior_124_Base
{
	int32 Tag = 124;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Execution_StaticLocalCounterBehavior_124_Derived : CT1_Execution_StaticLocalCounterBehavior_124_Base
{
	int32 Eval(int32 X) const override { return CT1_Execution_StaticLocalCounterBehavior_124_Base::Eval(X) * 2; }
}
bool Run_T1_Execution_StaticLocalCounterBehavior_124_Hierarchy()
{
	CT1_Execution_StaticLocalCounterBehavior_124_Base@ Obj = CT1_Execution_StaticLocalCounterBehavior_124_Derived();
	return Obj.Eval(4) == 256;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for StaticLocalCounterBehavior.
 * @topic Language
 */
int32 Run_T1_Execution_StaticLocalCounterBehavior_124_LoopAccum()
{
	int32 Acc = 124;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 131 ? Acc : -1;
}
/** @end */
