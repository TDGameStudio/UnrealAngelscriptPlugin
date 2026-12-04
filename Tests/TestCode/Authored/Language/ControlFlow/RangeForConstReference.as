/**
 * @version v1
 * @summary Core language coverage for ControlFlow RangeForConstReference (const).
 * @topic Language
 * @topic ControlFlow
 *
 * nominal // Nominal RangeForConstReference execution path.
 * boundary // Boundary reference parameter path for RangeForConstReference.
 * hierarchy // Class hierarchy interaction for RangeForConstReference.
 * loop-accum // Control-flow loop accumulation for RangeForConstReference.
 */
/**
 * @begin nominal
 * @summary Nominal RangeForConstReference execution path.
 * @topic Language
 */
struct FT1_ControlFlow_RangeForConstReference_52_Data
{
	int32 Base = 52;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_ControlFlow_RangeForConstReference_52_Nominal()
{
	FT1_ControlFlow_RangeForConstReference_52_Data D;
	int32 Sum = D.Accum(104);
	return Sum == 156 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for RangeForConstReference.
 * @topic Language
 */
int32 Helper_T1_ControlFlow_RangeForConstReference_52_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 52;
	return Result - Input;
}
bool Run_T1_ControlFlow_RangeForConstReference_52_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_ControlFlow_RangeForConstReference_52_Boundary(57, OutVal);
	return OutVal == 166 && Diff == 109;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for RangeForConstReference.
 * @topic Language
 */
class CT1_ControlFlow_RangeForConstReference_52_Base
{
	int32 Tag = 52;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_ControlFlow_RangeForConstReference_52_Derived : CT1_ControlFlow_RangeForConstReference_52_Base
{
	int32 Eval(int32 X) const override { return CT1_ControlFlow_RangeForConstReference_52_Base::Eval(X) * 2; }
}
bool Run_T1_ControlFlow_RangeForConstReference_52_Hierarchy()
{
	CT1_ControlFlow_RangeForConstReference_52_Base@ Obj = CT1_ControlFlow_RangeForConstReference_52_Derived();
	return Obj.Eval(4) == 112;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for RangeForConstReference.
 * @topic Language
 */
int32 Run_T1_ControlFlow_RangeForConstReference_52_LoopAccum()
{
	int32 Acc = 52;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 59 ? Acc : -1;
}
/** @end */
