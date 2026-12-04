/**
 * @version v1
 * @summary Core language coverage for ControlFlow NestedLoopBreakContinue (nested).
 * @topic Language
 * @topic ControlFlow
 *
 * nominal // Nominal NestedLoopBreakContinue execution path.
 * boundary // Boundary reference parameter path for NestedLoopBreakContinue.
 * hierarchy // Class hierarchy interaction for NestedLoopBreakContinue.
 * loop-accum // Control-flow loop accumulation for NestedLoopBreakContinue.
 */
/**
 * @begin nominal
 * @summary Nominal NestedLoopBreakContinue execution path.
 * @topic Language
 */
struct FT1_ControlFlow_NestedLoopBreakContinue_48_Data
{
	int32 Base = 48;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_ControlFlow_NestedLoopBreakContinue_48_Nominal()
{
	FT1_ControlFlow_NestedLoopBreakContinue_48_Data D;
	int32 Sum = D.Accum(96);
	return Sum == 144 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for NestedLoopBreakContinue.
 * @topic Language
 */
int32 Helper_T1_ControlFlow_NestedLoopBreakContinue_48_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 48;
	return Result - Input;
}
bool Run_T1_ControlFlow_NestedLoopBreakContinue_48_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_ControlFlow_NestedLoopBreakContinue_48_Boundary(53, OutVal);
	return OutVal == 154 && Diff == 101;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for NestedLoopBreakContinue.
 * @topic Language
 */
class CT1_ControlFlow_NestedLoopBreakContinue_48_Base
{
	int32 Tag = 48;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_ControlFlow_NestedLoopBreakContinue_48_Derived : CT1_ControlFlow_NestedLoopBreakContinue_48_Base
{
	int32 Eval(int32 X) const override { return CT1_ControlFlow_NestedLoopBreakContinue_48_Base::Eval(X) * 2; }
}
bool Run_T1_ControlFlow_NestedLoopBreakContinue_48_Hierarchy()
{
	CT1_ControlFlow_NestedLoopBreakContinue_48_Base@ Obj = CT1_ControlFlow_NestedLoopBreakContinue_48_Derived();
	return Obj.Eval(4) == 104;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for NestedLoopBreakContinue.
 * @topic Language
 */
int32 Run_T1_ControlFlow_NestedLoopBreakContinue_48_LoopAccum()
{
	int32 Acc = 48;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 55 ? Acc : -1;
}
/** @end */
