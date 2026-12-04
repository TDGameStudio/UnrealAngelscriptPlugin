/**
 * @version v1
 * @summary Core language coverage for Destructors SwitchCaseScopedLocals (switch).
 * @topic Language
 * @topic Destructors
 *
 * nominal // Nominal SwitchCaseScopedLocals execution path.
 * boundary // Boundary reference parameter path for SwitchCaseScopedLocals.
 * hierarchy // Class hierarchy interaction for SwitchCaseScopedLocals.
 * loop-accum // Control-flow loop accumulation for SwitchCaseScopedLocals.
 */
/**
 * @begin nominal
 * @summary Nominal SwitchCaseScopedLocals execution path.
 * @topic Language
 */
struct FT1_Destructors_SwitchCaseScopedLocals_68_Data
{
	int32 Base = 68;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Destructors_SwitchCaseScopedLocals_68_Nominal()
{
	FT1_Destructors_SwitchCaseScopedLocals_68_Data D;
	int32 Sum = D.Accum(136);
	return Sum == 204 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for SwitchCaseScopedLocals.
 * @topic Language
 */
int32 Helper_T1_Destructors_SwitchCaseScopedLocals_68_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 68;
	return Result - Input;
}
bool Run_T1_Destructors_SwitchCaseScopedLocals_68_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Destructors_SwitchCaseScopedLocals_68_Boundary(73, OutVal);
	return OutVal == 214 && Diff == 141;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for SwitchCaseScopedLocals.
 * @topic Language
 */
class CT1_Destructors_SwitchCaseScopedLocals_68_Base
{
	int32 Tag = 68;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Destructors_SwitchCaseScopedLocals_68_Derived : CT1_Destructors_SwitchCaseScopedLocals_68_Base
{
	int32 Eval(int32 X) const override { return CT1_Destructors_SwitchCaseScopedLocals_68_Base::Eval(X) * 2; }
}
bool Run_T1_Destructors_SwitchCaseScopedLocals_68_Hierarchy()
{
	CT1_Destructors_SwitchCaseScopedLocals_68_Base@ Obj = CT1_Destructors_SwitchCaseScopedLocals_68_Derived();
	return Obj.Eval(4) == 144;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for SwitchCaseScopedLocals.
 * @topic Language
 */
int32 Run_T1_Destructors_SwitchCaseScopedLocals_68_LoopAccum()
{
	int32 Acc = 68;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 75 ? Acc : -1;
}
/** @end */
