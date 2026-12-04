/**
 * @version v1
 * @summary Core language coverage for ControlFlow RangeForArrayMutation (array).
 * @topic Language
 * @topic ControlFlow
 *
 * nominal // Nominal RangeForArrayMutation execution path.
 * boundary // Boundary reference parameter path for RangeForArrayMutation.
 * hierarchy // Class hierarchy interaction for RangeForArrayMutation.
 * loop-accum // Control-flow loop accumulation for RangeForArrayMutation.
 */
/**
 * @begin nominal
 * @summary Nominal RangeForArrayMutation execution path.
 * @topic Language
 */
struct FT1_ControlFlow_RangeForArrayMutation_51_Data
{
	int32 Base = 51;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_ControlFlow_RangeForArrayMutation_51_Nominal()
{
	FT1_ControlFlow_RangeForArrayMutation_51_Data D;
	int32 Sum = D.Accum(102);
	return Sum == 153 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for RangeForArrayMutation.
 * @topic Language
 */
int32 Helper_T1_ControlFlow_RangeForArrayMutation_51_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 51;
	return Result - Input;
}
bool Run_T1_ControlFlow_RangeForArrayMutation_51_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_ControlFlow_RangeForArrayMutation_51_Boundary(56, OutVal);
	return OutVal == 163 && Diff == 107;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for RangeForArrayMutation.
 * @topic Language
 */
class CT1_ControlFlow_RangeForArrayMutation_51_Base
{
	int32 Tag = 51;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_ControlFlow_RangeForArrayMutation_51_Derived : CT1_ControlFlow_RangeForArrayMutation_51_Base
{
	int32 Eval(int32 X) const override { return CT1_ControlFlow_RangeForArrayMutation_51_Base::Eval(X) * 2; }
}
bool Run_T1_ControlFlow_RangeForArrayMutation_51_Hierarchy()
{
	CT1_ControlFlow_RangeForArrayMutation_51_Base@ Obj = CT1_ControlFlow_RangeForArrayMutation_51_Derived();
	return Obj.Eval(4) == 110;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for RangeForArrayMutation.
 * @topic Language
 */
int32 Run_T1_ControlFlow_RangeForArrayMutation_51_LoopAccum()
{
	int32 Acc = 51;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 58 ? Acc : -1;
}
/** @end */
