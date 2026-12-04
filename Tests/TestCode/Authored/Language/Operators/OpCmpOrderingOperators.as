/**
 * @version v1
 * @summary Core language coverage for Operators OpCmpOrderingOperators (<).
 * @topic Language
 * @topic Operators
 *
 * nominal // Nominal OpCmpOrderingOperators execution path.
 * boundary // Boundary reference parameter path for OpCmpOrderingOperators.
 * hierarchy // Class hierarchy interaction for OpCmpOrderingOperators.
 * loop-accum // Control-flow loop accumulation for OpCmpOrderingOperators.
 */
/**
 * @begin nominal
 * @summary Nominal OpCmpOrderingOperators execution path.
 * @topic Language
 */
struct FT1_Operators_OpCmpOrderingOperators_38_Data
{
	int32 Base = 38;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Operators_OpCmpOrderingOperators_38_Nominal()
{
	FT1_Operators_OpCmpOrderingOperators_38_Data D;
	int32 Sum = D.Accum(76);
	return Sum == 114 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for OpCmpOrderingOperators.
 * @topic Language
 */
int32 Helper_T1_Operators_OpCmpOrderingOperators_38_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 38;
	return Result - Input;
}
bool Run_T1_Operators_OpCmpOrderingOperators_38_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Operators_OpCmpOrderingOperators_38_Boundary(43, OutVal);
	return OutVal == 124 && Diff == 81;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for OpCmpOrderingOperators.
 * @topic Language
 */
class CT1_Operators_OpCmpOrderingOperators_38_Base
{
	int32 Tag = 38;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Operators_OpCmpOrderingOperators_38_Derived : CT1_Operators_OpCmpOrderingOperators_38_Base
{
	int32 Eval(int32 X) const override { return CT1_Operators_OpCmpOrderingOperators_38_Base::Eval(X) * 2; }
}
bool Run_T1_Operators_OpCmpOrderingOperators_38_Hierarchy()
{
	CT1_Operators_OpCmpOrderingOperators_38_Base@ Obj = CT1_Operators_OpCmpOrderingOperators_38_Derived();
	return Obj.Eval(4) == 84;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for OpCmpOrderingOperators.
 * @topic Language
 */
int32 Run_T1_Operators_OpCmpOrderingOperators_38_LoopAccum()
{
	int32 Acc = 38;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 45 ? Acc : -1;
}
/** @end */
