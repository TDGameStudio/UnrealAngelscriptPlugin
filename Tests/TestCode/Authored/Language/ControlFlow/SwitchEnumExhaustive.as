/**
 * @version v1
 * @summary Core language coverage for ControlFlow SwitchEnumExhaustive (enum).
 * @topic Language
 * @topic ControlFlow
 *
 * nominal // Nominal SwitchEnumExhaustive execution path.
 * boundary // Boundary reference parameter path for SwitchEnumExhaustive.
 * hierarchy // Class hierarchy interaction for SwitchEnumExhaustive.
 * loop-accum // Control-flow loop accumulation for SwitchEnumExhaustive.
 */
/**
 * @begin nominal
 * @summary Nominal SwitchEnumExhaustive execution path.
 * @topic Language
 */
struct FT1_ControlFlow_SwitchEnumExhaustive_46_Data
{
	int32 Base = 46;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_ControlFlow_SwitchEnumExhaustive_46_Nominal()
{
	FT1_ControlFlow_SwitchEnumExhaustive_46_Data D;
	int32 Sum = D.Accum(92);
	return Sum == 138 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for SwitchEnumExhaustive.
 * @topic Language
 */
int32 Helper_T1_ControlFlow_SwitchEnumExhaustive_46_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 46;
	return Result - Input;
}
bool Run_T1_ControlFlow_SwitchEnumExhaustive_46_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_ControlFlow_SwitchEnumExhaustive_46_Boundary(51, OutVal);
	return OutVal == 148 && Diff == 97;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for SwitchEnumExhaustive.
 * @topic Language
 */
class CT1_ControlFlow_SwitchEnumExhaustive_46_Base
{
	int32 Tag = 46;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_ControlFlow_SwitchEnumExhaustive_46_Derived : CT1_ControlFlow_SwitchEnumExhaustive_46_Base
{
	int32 Eval(int32 X) const override { return CT1_ControlFlow_SwitchEnumExhaustive_46_Base::Eval(X) * 2; }
}
bool Run_T1_ControlFlow_SwitchEnumExhaustive_46_Hierarchy()
{
	CT1_ControlFlow_SwitchEnumExhaustive_46_Base@ Obj = CT1_ControlFlow_SwitchEnumExhaustive_46_Derived();
	return Obj.Eval(4) == 100;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for SwitchEnumExhaustive.
 * @topic Language
 */
int32 Run_T1_ControlFlow_SwitchEnumExhaustive_46_LoopAccum()
{
	int32 Acc = 46;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 53 ? Acc : -1;
}
/** @end */
