/**
 * @version v1
 * @summary Core language coverage for ControlFlow IfElseIfLadderCoverage (ladder).
 * @topic Language
 * @topic ControlFlow
 *
 * nominal // Nominal IfElseIfLadderCoverage execution path.
 * boundary // Boundary reference parameter path for IfElseIfLadderCoverage.
 * hierarchy // Class hierarchy interaction for IfElseIfLadderCoverage.
 * loop-accum // Control-flow loop accumulation for IfElseIfLadderCoverage.
 */
/**
 * @begin nominal
 * @summary Nominal IfElseIfLadderCoverage execution path.
 * @topic Language
 */
struct FT1_ControlFlow_IfElseIfLadderCoverage_56_Data
{
	int32 Base = 56;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_ControlFlow_IfElseIfLadderCoverage_56_Nominal()
{
	FT1_ControlFlow_IfElseIfLadderCoverage_56_Data D;
	int32 Sum = D.Accum(112);
	return Sum == 168 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for IfElseIfLadderCoverage.
 * @topic Language
 */
int32 Helper_T1_ControlFlow_IfElseIfLadderCoverage_56_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 56;
	return Result - Input;
}
bool Run_T1_ControlFlow_IfElseIfLadderCoverage_56_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_ControlFlow_IfElseIfLadderCoverage_56_Boundary(61, OutVal);
	return OutVal == 178 && Diff == 117;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for IfElseIfLadderCoverage.
 * @topic Language
 */
class CT1_ControlFlow_IfElseIfLadderCoverage_56_Base
{
	int32 Tag = 56;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_ControlFlow_IfElseIfLadderCoverage_56_Derived : CT1_ControlFlow_IfElseIfLadderCoverage_56_Base
{
	int32 Eval(int32 X) const override { return CT1_ControlFlow_IfElseIfLadderCoverage_56_Base::Eval(X) * 2; }
}
bool Run_T1_ControlFlow_IfElseIfLadderCoverage_56_Hierarchy()
{
	CT1_ControlFlow_IfElseIfLadderCoverage_56_Base@ Obj = CT1_ControlFlow_IfElseIfLadderCoverage_56_Derived();
	return Obj.Eval(4) == 120;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for IfElseIfLadderCoverage.
 * @topic Language
 */
int32 Run_T1_ControlFlow_IfElseIfLadderCoverage_56_LoopAccum()
{
	int32 Acc = 56;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 63 ? Acc : -1;
}
/** @end */
