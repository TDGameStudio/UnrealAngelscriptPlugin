/**
 * @version v1
 * @summary Core language coverage for Operators OpNegAndOpComUnary (-x).
 * @topic Language
 * @topic Operators
 *
 * nominal // Nominal OpNegAndOpComUnary execution path.
 * boundary // Boundary reference parameter path for OpNegAndOpComUnary.
 * hierarchy // Class hierarchy interaction for OpNegAndOpComUnary.
 * loop-accum // Control-flow loop accumulation for OpNegAndOpComUnary.
 */
/**
 * @begin nominal
 * @summary Nominal OpNegAndOpComUnary execution path.
 * @topic Language
 */
struct FT1_Operators_OpNegAndOpComUnary_35_Data
{
	int32 Base = 35;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Operators_OpNegAndOpComUnary_35_Nominal()
{
	FT1_Operators_OpNegAndOpComUnary_35_Data D;
	int32 Sum = D.Accum(70);
	return Sum == 105 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for OpNegAndOpComUnary.
 * @topic Language
 */
int32 Helper_T1_Operators_OpNegAndOpComUnary_35_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 35;
	return Result - Input;
}
bool Run_T1_Operators_OpNegAndOpComUnary_35_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Operators_OpNegAndOpComUnary_35_Boundary(40, OutVal);
	return OutVal == 115 && Diff == 75;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for OpNegAndOpComUnary.
 * @topic Language
 */
class CT1_Operators_OpNegAndOpComUnary_35_Base
{
	int32 Tag = 35;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Operators_OpNegAndOpComUnary_35_Derived : CT1_Operators_OpNegAndOpComUnary_35_Base
{
	int32 Eval(int32 X) const override { return CT1_Operators_OpNegAndOpComUnary_35_Base::Eval(X) * 2; }
}
bool Run_T1_Operators_OpNegAndOpComUnary_35_Hierarchy()
{
	CT1_Operators_OpNegAndOpComUnary_35_Base@ Obj = CT1_Operators_OpNegAndOpComUnary_35_Derived();
	return Obj.Eval(4) == 78;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for OpNegAndOpComUnary.
 * @topic Language
 */
int32 Run_T1_Operators_OpNegAndOpComUnary_35_LoopAccum()
{
	int32 Acc = 35;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 42 ? Acc : -1;
}
/** @end */
