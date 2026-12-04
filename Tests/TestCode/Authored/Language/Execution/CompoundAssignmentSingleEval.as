/**
 * @version v1
 * @summary Core language coverage for Execution CompoundAssignmentSingleEval (compound).
 * @topic Language
 * @topic Execution
 *
 * nominal // Nominal CompoundAssignmentSingleEval execution path.
 * boundary // Boundary reference parameter path for CompoundAssignmentSingleEval.
 * hierarchy // Class hierarchy interaction for CompoundAssignmentSingleEval.
 * loop-accum // Control-flow loop accumulation for CompoundAssignmentSingleEval.
 */
/**
 * @begin nominal
 * @summary Nominal CompoundAssignmentSingleEval execution path.
 * @topic Language
 */
struct FT1_Execution_CompoundAssignmentSingleEval_125_Data
{
	int32 Base = 125;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Execution_CompoundAssignmentSingleEval_125_Nominal()
{
	FT1_Execution_CompoundAssignmentSingleEval_125_Data D;
	int32 Sum = D.Accum(250);
	return Sum == 375 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for CompoundAssignmentSingleEval.
 * @topic Language
 */
int32 Helper_T1_Execution_CompoundAssignmentSingleEval_125_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 125;
	return Result - Input;
}
bool Run_T1_Execution_CompoundAssignmentSingleEval_125_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Execution_CompoundAssignmentSingleEval_125_Boundary(130, OutVal);
	return OutVal == 385 && Diff == 255;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for CompoundAssignmentSingleEval.
 * @topic Language
 */
class CT1_Execution_CompoundAssignmentSingleEval_125_Base
{
	int32 Tag = 125;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Execution_CompoundAssignmentSingleEval_125_Derived : CT1_Execution_CompoundAssignmentSingleEval_125_Base
{
	int32 Eval(int32 X) const override { return CT1_Execution_CompoundAssignmentSingleEval_125_Base::Eval(X) * 2; }
}
bool Run_T1_Execution_CompoundAssignmentSingleEval_125_Hierarchy()
{
	CT1_Execution_CompoundAssignmentSingleEval_125_Base@ Obj = CT1_Execution_CompoundAssignmentSingleEval_125_Derived();
	return Obj.Eval(4) == 258;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for CompoundAssignmentSingleEval.
 * @topic Language
 */
int32 Run_T1_Execution_CompoundAssignmentSingleEval_125_LoopAccum()
{
	int32 Acc = 125;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 132 ? Acc : -1;
}
/** @end */
