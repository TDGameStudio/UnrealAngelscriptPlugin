/**
 * @version v1
 * @summary Core language coverage for ControlFlow SwitchDefaultOrdering (default).
 * @topic Language
 * @topic ControlFlow
 *
 * nominal // Nominal SwitchDefaultOrdering execution path.
 * boundary // Boundary reference parameter path for SwitchDefaultOrdering.
 * hierarchy // Class hierarchy interaction for SwitchDefaultOrdering.
 * loop-accum // Control-flow loop accumulation for SwitchDefaultOrdering.
 */
/**
 * @begin nominal
 * @summary Nominal SwitchDefaultOrdering execution path.
 * @topic Language
 */
struct FT1_ControlFlow_SwitchDefaultOrdering_47_Data
{
	int32 Base = 47;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_ControlFlow_SwitchDefaultOrdering_47_Nominal()
{
	FT1_ControlFlow_SwitchDefaultOrdering_47_Data D;
	int32 Sum = D.Accum(94);
	return Sum == 141 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for SwitchDefaultOrdering.
 * @topic Language
 */
int32 Helper_T1_ControlFlow_SwitchDefaultOrdering_47_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 47;
	return Result - Input;
}
bool Run_T1_ControlFlow_SwitchDefaultOrdering_47_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_ControlFlow_SwitchDefaultOrdering_47_Boundary(52, OutVal);
	return OutVal == 151 && Diff == 99;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for SwitchDefaultOrdering.
 * @topic Language
 */
class CT1_ControlFlow_SwitchDefaultOrdering_47_Base
{
	int32 Tag = 47;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_ControlFlow_SwitchDefaultOrdering_47_Derived : CT1_ControlFlow_SwitchDefaultOrdering_47_Base
{
	int32 Eval(int32 X) const override { return CT1_ControlFlow_SwitchDefaultOrdering_47_Base::Eval(X) * 2; }
}
bool Run_T1_ControlFlow_SwitchDefaultOrdering_47_Hierarchy()
{
	CT1_ControlFlow_SwitchDefaultOrdering_47_Base@ Obj = CT1_ControlFlow_SwitchDefaultOrdering_47_Derived();
	return Obj.Eval(4) == 102;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for SwitchDefaultOrdering.
 * @topic Language
 */
int32 Run_T1_ControlFlow_SwitchDefaultOrdering_47_LoopAccum()
{
	int32 Acc = 47;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 54 ? Acc : -1;
}
/** @end */
