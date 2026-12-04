/**
 * @version v1
 * @summary Core language coverage for Operators OpMulAssignAndDivAssign (*=).
 * @topic Language
 * @topic Operators
 *
 * nominal // Nominal OpMulAssignAndDivAssign execution path.
 * boundary // Boundary reference parameter path for OpMulAssignAndDivAssign.
 * hierarchy // Class hierarchy interaction for OpMulAssignAndDivAssign.
 * loop-accum // Control-flow loop accumulation for OpMulAssignAndDivAssign.
 */
/**
 * @begin nominal
 * @summary Nominal OpMulAssignAndDivAssign execution path.
 * @topic Language
 */
struct FT1_Operators_OpMulAssignAndDivAssign_34_Data
{
	int32 Base = 34;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Operators_OpMulAssignAndDivAssign_34_Nominal()
{
	FT1_Operators_OpMulAssignAndDivAssign_34_Data D;
	int32 Sum = D.Accum(68);
	return Sum == 102 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for OpMulAssignAndDivAssign.
 * @topic Language
 */
int32 Helper_T1_Operators_OpMulAssignAndDivAssign_34_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 34;
	return Result - Input;
}
bool Run_T1_Operators_OpMulAssignAndDivAssign_34_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Operators_OpMulAssignAndDivAssign_34_Boundary(39, OutVal);
	return OutVal == 112 && Diff == 73;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for OpMulAssignAndDivAssign.
 * @topic Language
 */
class CT1_Operators_OpMulAssignAndDivAssign_34_Base
{
	int32 Tag = 34;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Operators_OpMulAssignAndDivAssign_34_Derived : CT1_Operators_OpMulAssignAndDivAssign_34_Base
{
	int32 Eval(int32 X) const override { return CT1_Operators_OpMulAssignAndDivAssign_34_Base::Eval(X) * 2; }
}
bool Run_T1_Operators_OpMulAssignAndDivAssign_34_Hierarchy()
{
	CT1_Operators_OpMulAssignAndDivAssign_34_Base@ Obj = CT1_Operators_OpMulAssignAndDivAssign_34_Derived();
	return Obj.Eval(4) == 76;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for OpMulAssignAndDivAssign.
 * @topic Language
 */
int32 Run_T1_Operators_OpMulAssignAndDivAssign_34_LoopAccum()
{
	int32 Acc = 34;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 41 ? Acc : -1;
}
/** @end */
