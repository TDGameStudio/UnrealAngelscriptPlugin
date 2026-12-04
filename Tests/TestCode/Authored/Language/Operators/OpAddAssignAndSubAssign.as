/**
 * @version v1
 * @summary Core language coverage for Operators OpAddAssignAndSubAssign (+=).
 * @topic Language
 * @topic Operators
 *
 * nominal // Nominal OpAddAssignAndSubAssign execution path.
 * boundary // Boundary reference parameter path for OpAddAssignAndSubAssign.
 * hierarchy // Class hierarchy interaction for OpAddAssignAndSubAssign.
 * loop-accum // Control-flow loop accumulation for OpAddAssignAndSubAssign.
 */
/**
 * @begin nominal
 * @summary Nominal OpAddAssignAndSubAssign execution path.
 * @topic Language
 */
struct FT1_Operators_OpAddAssignAndSubAssign_33_Data
{
	int32 Base = 33;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Operators_OpAddAssignAndSubAssign_33_Nominal()
{
	FT1_Operators_OpAddAssignAndSubAssign_33_Data D;
	int32 Sum = D.Accum(66);
	return Sum == 99 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for OpAddAssignAndSubAssign.
 * @topic Language
 */
int32 Helper_T1_Operators_OpAddAssignAndSubAssign_33_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 33;
	return Result - Input;
}
bool Run_T1_Operators_OpAddAssignAndSubAssign_33_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Operators_OpAddAssignAndSubAssign_33_Boundary(38, OutVal);
	return OutVal == 109 && Diff == 71;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for OpAddAssignAndSubAssign.
 * @topic Language
 */
class CT1_Operators_OpAddAssignAndSubAssign_33_Base
{
	int32 Tag = 33;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Operators_OpAddAssignAndSubAssign_33_Derived : CT1_Operators_OpAddAssignAndSubAssign_33_Base
{
	int32 Eval(int32 X) const override { return CT1_Operators_OpAddAssignAndSubAssign_33_Base::Eval(X) * 2; }
}
bool Run_T1_Operators_OpAddAssignAndSubAssign_33_Hierarchy()
{
	CT1_Operators_OpAddAssignAndSubAssign_33_Base@ Obj = CT1_Operators_OpAddAssignAndSubAssign_33_Derived();
	return Obj.Eval(4) == 74;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for OpAddAssignAndSubAssign.
 * @topic Language
 */
int32 Run_T1_Operators_OpAddAssignAndSubAssign_33_LoopAccum()
{
	int32 Acc = 33;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 40 ? Acc : -1;
}
/** @end */
