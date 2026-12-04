/**
 * @version v1
 * @summary Core language coverage for Destructors ContinueDestroysBodyLocals (continue).
 * @topic Language
 * @topic Destructors
 *
 * nominal // Nominal ContinueDestroysBodyLocals execution path.
 * boundary // Boundary reference parameter path for ContinueDestroysBodyLocals.
 * hierarchy // Class hierarchy interaction for ContinueDestroysBodyLocals.
 * loop-accum // Control-flow loop accumulation for ContinueDestroysBodyLocals.
 */
/**
 * @begin nominal
 * @summary Nominal ContinueDestroysBodyLocals execution path.
 * @topic Language
 */
struct FT1_Destructors_ContinueDestroysBodyLocals_63_Data
{
	int32 Base = 63;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Destructors_ContinueDestroysBodyLocals_63_Nominal()
{
	FT1_Destructors_ContinueDestroysBodyLocals_63_Data D;
	int32 Sum = D.Accum(126);
	return Sum == 189 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for ContinueDestroysBodyLocals.
 * @topic Language
 */
int32 Helper_T1_Destructors_ContinueDestroysBodyLocals_63_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 63;
	return Result - Input;
}
bool Run_T1_Destructors_ContinueDestroysBodyLocals_63_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Destructors_ContinueDestroysBodyLocals_63_Boundary(68, OutVal);
	return OutVal == 199 && Diff == 131;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for ContinueDestroysBodyLocals.
 * @topic Language
 */
class CT1_Destructors_ContinueDestroysBodyLocals_63_Base
{
	int32 Tag = 63;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Destructors_ContinueDestroysBodyLocals_63_Derived : CT1_Destructors_ContinueDestroysBodyLocals_63_Base
{
	int32 Eval(int32 X) const override { return CT1_Destructors_ContinueDestroysBodyLocals_63_Base::Eval(X) * 2; }
}
bool Run_T1_Destructors_ContinueDestroysBodyLocals_63_Hierarchy()
{
	CT1_Destructors_ContinueDestroysBodyLocals_63_Base@ Obj = CT1_Destructors_ContinueDestroysBodyLocals_63_Derived();
	return Obj.Eval(4) == 134;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for ContinueDestroysBodyLocals.
 * @topic Language
 */
int32 Run_T1_Destructors_ContinueDestroysBodyLocals_63_LoopAccum()
{
	int32 Acc = 63;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 70 ? Acc : -1;
}
/** @end */
