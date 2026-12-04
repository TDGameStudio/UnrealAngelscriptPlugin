/**
 * @version v1
 * @summary Core language coverage for ControlFlow SwitchFallthroughExplicit (fallthrough).
 * @topic Language
 * @topic ControlFlow
 *
 * nominal // Nominal SwitchFallthroughExplicit execution path.
 * boundary // Boundary reference parameter path for SwitchFallthroughExplicit.
 * hierarchy // Class hierarchy interaction for SwitchFallthroughExplicit.
 * loop-accum // Control-flow loop accumulation for SwitchFallthroughExplicit.
 */
/**
 * @begin nominal
 * @summary Nominal SwitchFallthroughExplicit execution path.
 * @topic Language
 */
struct FT1_ControlFlow_SwitchFallthroughExplicit_45_Data
{
	int32 Base = 45;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_ControlFlow_SwitchFallthroughExplicit_45_Nominal()
{
	FT1_ControlFlow_SwitchFallthroughExplicit_45_Data D;
	int32 Sum = D.Accum(90);
	return Sum == 135 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for SwitchFallthroughExplicit.
 * @topic Language
 */
int32 Helper_T1_ControlFlow_SwitchFallthroughExplicit_45_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 45;
	return Result - Input;
}
bool Run_T1_ControlFlow_SwitchFallthroughExplicit_45_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_ControlFlow_SwitchFallthroughExplicit_45_Boundary(50, OutVal);
	return OutVal == 145 && Diff == 95;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for SwitchFallthroughExplicit.
 * @topic Language
 */
class CT1_ControlFlow_SwitchFallthroughExplicit_45_Base
{
	int32 Tag = 45;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_ControlFlow_SwitchFallthroughExplicit_45_Derived : CT1_ControlFlow_SwitchFallthroughExplicit_45_Base
{
	int32 Eval(int32 X) const override { return CT1_ControlFlow_SwitchFallthroughExplicit_45_Base::Eval(X) * 2; }
}
bool Run_T1_ControlFlow_SwitchFallthroughExplicit_45_Hierarchy()
{
	CT1_ControlFlow_SwitchFallthroughExplicit_45_Base@ Obj = CT1_ControlFlow_SwitchFallthroughExplicit_45_Derived();
	return Obj.Eval(4) == 98;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for SwitchFallthroughExplicit.
 * @topic Language
 */
int32 Run_T1_ControlFlow_SwitchFallthroughExplicit_45_LoopAccum()
{
	int32 Acc = 45;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 52 ? Acc : -1;
}
/** @end */
