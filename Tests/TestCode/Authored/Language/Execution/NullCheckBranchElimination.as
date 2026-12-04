/**
 * @version v1
 * @summary Core language coverage for Execution NullCheckBranchElimination (nullchk).
 * @topic Language
 * @topic Execution
 *
 * nominal // Nominal NullCheckBranchElimination execution path.
 * boundary // Boundary reference parameter path for NullCheckBranchElimination.
 * hierarchy // Class hierarchy interaction for NullCheckBranchElimination.
 * loop-accum // Control-flow loop accumulation for NullCheckBranchElimination.
 */
/**
 * @begin nominal
 * @summary Nominal NullCheckBranchElimination execution path.
 * @topic Language
 */
struct FT1_Execution_NullCheckBranchElimination_130_Data
{
	int32 Base = 130;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Execution_NullCheckBranchElimination_130_Nominal()
{
	FT1_Execution_NullCheckBranchElimination_130_Data D;
	int32 Sum = D.Accum(260);
	return Sum == 390 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for NullCheckBranchElimination.
 * @topic Language
 */
int32 Helper_T1_Execution_NullCheckBranchElimination_130_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 130;
	return Result - Input;
}
bool Run_T1_Execution_NullCheckBranchElimination_130_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Execution_NullCheckBranchElimination_130_Boundary(135, OutVal);
	return OutVal == 400 && Diff == 265;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for NullCheckBranchElimination.
 * @topic Language
 */
class CT1_Execution_NullCheckBranchElimination_130_Base
{
	int32 Tag = 130;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Execution_NullCheckBranchElimination_130_Derived : CT1_Execution_NullCheckBranchElimination_130_Base
{
	int32 Eval(int32 X) const override { return CT1_Execution_NullCheckBranchElimination_130_Base::Eval(X) * 2; }
}
bool Run_T1_Execution_NullCheckBranchElimination_130_Hierarchy()
{
	CT1_Execution_NullCheckBranchElimination_130_Base@ Obj = CT1_Execution_NullCheckBranchElimination_130_Derived();
	return Obj.Eval(4) == 268;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for NullCheckBranchElimination.
 * @topic Language
 */
int32 Run_T1_Execution_NullCheckBranchElimination_130_LoopAccum()
{
	int32 Acc = 130;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 137 ? Acc : -1;
}
/** @end */
