/**
 * @version v1
 * @summary Core language coverage for ControlFlow SwitchNegativeCaseLabels (negative).
 * @topic Language
 * @topic ControlFlow
 *
 * nominal // Nominal SwitchNegativeCaseLabels execution path.
 * boundary // Boundary reference parameter path for SwitchNegativeCaseLabels.
 * hierarchy // Class hierarchy interaction for SwitchNegativeCaseLabels.
 * loop-accum // Control-flow loop accumulation for SwitchNegativeCaseLabels.
 */
/**
 * @begin nominal
 * @summary Nominal SwitchNegativeCaseLabels execution path.
 * @topic Language
 */
struct FT1_ControlFlow_SwitchNegativeCaseLabels_58_Data
{
	int32 Base = 58;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_ControlFlow_SwitchNegativeCaseLabels_58_Nominal()
{
	FT1_ControlFlow_SwitchNegativeCaseLabels_58_Data D;
	int32 Sum = D.Accum(116);
	return Sum == 174 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for SwitchNegativeCaseLabels.
 * @topic Language
 */
int32 Helper_T1_ControlFlow_SwitchNegativeCaseLabels_58_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 58;
	return Result - Input;
}
bool Run_T1_ControlFlow_SwitchNegativeCaseLabels_58_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_ControlFlow_SwitchNegativeCaseLabels_58_Boundary(63, OutVal);
	return OutVal == 184 && Diff == 121;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for SwitchNegativeCaseLabels.
 * @topic Language
 */
class CT1_ControlFlow_SwitchNegativeCaseLabels_58_Base
{
	int32 Tag = 58;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_ControlFlow_SwitchNegativeCaseLabels_58_Derived : CT1_ControlFlow_SwitchNegativeCaseLabels_58_Base
{
	int32 Eval(int32 X) const override { return CT1_ControlFlow_SwitchNegativeCaseLabels_58_Base::Eval(X) * 2; }
}
bool Run_T1_ControlFlow_SwitchNegativeCaseLabels_58_Hierarchy()
{
	CT1_ControlFlow_SwitchNegativeCaseLabels_58_Base@ Obj = CT1_ControlFlow_SwitchNegativeCaseLabels_58_Derived();
	return Obj.Eval(4) == 124;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for SwitchNegativeCaseLabels.
 * @topic Language
 */
int32 Run_T1_ControlFlow_SwitchNegativeCaseLabels_58_LoopAccum()
{
	int32 Acc = 58;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 65 ? Acc : -1;
}
/** @end */
