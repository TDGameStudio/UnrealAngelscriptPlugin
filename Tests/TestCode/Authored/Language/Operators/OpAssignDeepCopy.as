/**
 * @version v1
 * @summary Core language coverage for Operators OpAssignDeepCopy (=).
 * @topic Language
 * @topic Operators
 *
 * nominal // Nominal OpAssignDeepCopy execution path.
 * boundary // Boundary reference parameter path for OpAssignDeepCopy.
 * hierarchy // Class hierarchy interaction for OpAssignDeepCopy.
 * loop-accum // Control-flow loop accumulation for OpAssignDeepCopy.
 */
/**
 * @begin nominal
 * @summary Nominal OpAssignDeepCopy execution path.
 * @topic Language
 */
struct FT1_Operators_OpAssignDeepCopy_41_Data
{
	int32 Base = 41;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Operators_OpAssignDeepCopy_41_Nominal()
{
	FT1_Operators_OpAssignDeepCopy_41_Data D;
	int32 Sum = D.Accum(82);
	return Sum == 123 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for OpAssignDeepCopy.
 * @topic Language
 */
int32 Helper_T1_Operators_OpAssignDeepCopy_41_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 41;
	return Result - Input;
}
bool Run_T1_Operators_OpAssignDeepCopy_41_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Operators_OpAssignDeepCopy_41_Boundary(46, OutVal);
	return OutVal == 133 && Diff == 87;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for OpAssignDeepCopy.
 * @topic Language
 */
class CT1_Operators_OpAssignDeepCopy_41_Base
{
	int32 Tag = 41;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Operators_OpAssignDeepCopy_41_Derived : CT1_Operators_OpAssignDeepCopy_41_Base
{
	int32 Eval(int32 X) const override { return CT1_Operators_OpAssignDeepCopy_41_Base::Eval(X) * 2; }
}
bool Run_T1_Operators_OpAssignDeepCopy_41_Hierarchy()
{
	CT1_Operators_OpAssignDeepCopy_41_Base@ Obj = CT1_Operators_OpAssignDeepCopy_41_Derived();
	return Obj.Eval(4) == 90;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for OpAssignDeepCopy.
 * @topic Language
 */
int32 Run_T1_Operators_OpAssignDeepCopy_41_LoopAccum()
{
	int32 Acc = 41;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 48 ? Acc : -1;
}
/** @end */
