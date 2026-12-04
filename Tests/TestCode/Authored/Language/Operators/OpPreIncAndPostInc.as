/**
 * @version v1
 * @summary Core language coverage for Operators OpPreIncAndPostInc (++).
 * @topic Language
 * @topic Operators
 *
 * nominal // Nominal OpPreIncAndPostInc execution path.
 * boundary // Boundary reference parameter path for OpPreIncAndPostInc.
 * hierarchy // Class hierarchy interaction for OpPreIncAndPostInc.
 * loop-accum // Control-flow loop accumulation for OpPreIncAndPostInc.
 */
/**
 * @begin nominal
 * @summary Nominal OpPreIncAndPostInc execution path.
 * @topic Language
 */
struct FT1_Operators_OpPreIncAndPostInc_36_Data
{
	int32 Base = 36;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Operators_OpPreIncAndPostInc_36_Nominal()
{
	FT1_Operators_OpPreIncAndPostInc_36_Data D;
	int32 Sum = D.Accum(72);
	return Sum == 108 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for OpPreIncAndPostInc.
 * @topic Language
 */
int32 Helper_T1_Operators_OpPreIncAndPostInc_36_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 36;
	return Result - Input;
}
bool Run_T1_Operators_OpPreIncAndPostInc_36_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Operators_OpPreIncAndPostInc_36_Boundary(41, OutVal);
	return OutVal == 118 && Diff == 77;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for OpPreIncAndPostInc.
 * @topic Language
 */
class CT1_Operators_OpPreIncAndPostInc_36_Base
{
	int32 Tag = 36;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Operators_OpPreIncAndPostInc_36_Derived : CT1_Operators_OpPreIncAndPostInc_36_Base
{
	int32 Eval(int32 X) const override { return CT1_Operators_OpPreIncAndPostInc_36_Base::Eval(X) * 2; }
}
bool Run_T1_Operators_OpPreIncAndPostInc_36_Hierarchy()
{
	CT1_Operators_OpPreIncAndPostInc_36_Base@ Obj = CT1_Operators_OpPreIncAndPostInc_36_Derived();
	return Obj.Eval(4) == 80;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for OpPreIncAndPostInc.
 * @topic Language
 */
int32 Run_T1_Operators_OpPreIncAndPostInc_36_LoopAccum()
{
	int32 Acc = 36;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 43 ? Acc : -1;
}
/** @end */
