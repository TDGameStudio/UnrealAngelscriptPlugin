/**
 * @version v1
 * @summary Core language coverage for Operators OpAddAndOpAddReverse (+).
 * @topic Language
 * @topic Operators
 *
 * nominal // Nominal OpAddAndOpAddReverse execution path.
 * boundary // Boundary reference parameter path for OpAddAndOpAddReverse.
 * hierarchy // Class hierarchy interaction for OpAddAndOpAddReverse.
 * loop-accum // Control-flow loop accumulation for OpAddAndOpAddReverse.
 */
/**
 * @begin nominal
 * @summary Nominal OpAddAndOpAddReverse execution path.
 * @topic Language
 */
struct FT1_Operators_OpAddAndOpAddReverse_29_Data
{
	int32 Base = 29;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Operators_OpAddAndOpAddReverse_29_Nominal()
{
	FT1_Operators_OpAddAndOpAddReverse_29_Data D;
	int32 Sum = D.Accum(58);
	return Sum == 87 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for OpAddAndOpAddReverse.
 * @topic Language
 */
int32 Helper_T1_Operators_OpAddAndOpAddReverse_29_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 29;
	return Result - Input;
}
bool Run_T1_Operators_OpAddAndOpAddReverse_29_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Operators_OpAddAndOpAddReverse_29_Boundary(34, OutVal);
	return OutVal == 97 && Diff == 63;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for OpAddAndOpAddReverse.
 * @topic Language
 */
class CT1_Operators_OpAddAndOpAddReverse_29_Base
{
	int32 Tag = 29;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Operators_OpAddAndOpAddReverse_29_Derived : CT1_Operators_OpAddAndOpAddReverse_29_Base
{
	int32 Eval(int32 X) const override { return CT1_Operators_OpAddAndOpAddReverse_29_Base::Eval(X) * 2; }
}
bool Run_T1_Operators_OpAddAndOpAddReverse_29_Hierarchy()
{
	CT1_Operators_OpAddAndOpAddReverse_29_Base@ Obj = CT1_Operators_OpAddAndOpAddReverse_29_Derived();
	return Obj.Eval(4) == 66;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for OpAddAndOpAddReverse.
 * @topic Language
 */
int32 Run_T1_Operators_OpAddAndOpAddReverse_29_LoopAccum()
{
	int32 Acc = 29;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 36 ? Acc : -1;
}
/** @end */
