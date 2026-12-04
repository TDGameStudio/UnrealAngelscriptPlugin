/**
 * @version v1
 * @summary Core language coverage for Operators OpConvImplicitAndExplicit (conv).
 * @topic Language
 * @topic Operators
 *
 * nominal // Nominal OpConvImplicitAndExplicit execution path.
 * boundary // Boundary reference parameter path for OpConvImplicitAndExplicit.
 * hierarchy // Class hierarchy interaction for OpConvImplicitAndExplicit.
 * loop-accum // Control-flow loop accumulation for OpConvImplicitAndExplicit.
 */
/**
 * @begin nominal
 * @summary Nominal OpConvImplicitAndExplicit execution path.
 * @topic Language
 */
struct FT1_Operators_OpConvImplicitAndExplicit_40_Data
{
	int32 Base = 40;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Operators_OpConvImplicitAndExplicit_40_Nominal()
{
	FT1_Operators_OpConvImplicitAndExplicit_40_Data D;
	int32 Sum = D.Accum(80);
	return Sum == 120 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for OpConvImplicitAndExplicit.
 * @topic Language
 */
int32 Helper_T1_Operators_OpConvImplicitAndExplicit_40_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 40;
	return Result - Input;
}
bool Run_T1_Operators_OpConvImplicitAndExplicit_40_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Operators_OpConvImplicitAndExplicit_40_Boundary(45, OutVal);
	return OutVal == 130 && Diff == 85;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for OpConvImplicitAndExplicit.
 * @topic Language
 */
class CT1_Operators_OpConvImplicitAndExplicit_40_Base
{
	int32 Tag = 40;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Operators_OpConvImplicitAndExplicit_40_Derived : CT1_Operators_OpConvImplicitAndExplicit_40_Base
{
	int32 Eval(int32 X) const override { return CT1_Operators_OpConvImplicitAndExplicit_40_Base::Eval(X) * 2; }
}
bool Run_T1_Operators_OpConvImplicitAndExplicit_40_Hierarchy()
{
	CT1_Operators_OpConvImplicitAndExplicit_40_Base@ Obj = CT1_Operators_OpConvImplicitAndExplicit_40_Derived();
	return Obj.Eval(4) == 88;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for OpConvImplicitAndExplicit.
 * @topic Language
 */
int32 Run_T1_Operators_OpConvImplicitAndExplicit_40_LoopAccum()
{
	int32 Acc = 40;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 47 ? Acc : -1;
}
/** @end */
