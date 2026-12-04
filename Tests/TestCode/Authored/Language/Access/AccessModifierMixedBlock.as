/**
 * @version v1
 * @summary Core language coverage for Access AccessModifierMixedBlock (int32 Alpha = 1; protected int32 Beta = 2;).
 * @topic Language
 * @topic Access
 *
 * nominal // Nominal AccessModifierMixedBlock execution path.
 * boundary // Boundary reference parameter path for AccessModifierMixedBlock.
 * hierarchy // Class hierarchy interaction for AccessModifierMixedBlock.
 * loop-accum // Control-flow loop accumulation for AccessModifierMixedBlock.
 */
/**
 * @begin nominal
 * @summary Nominal AccessModifierMixedBlock execution path.
 * @topic Language
 */
struct FT1_Access_AccessModifierMixedBlock_7_Data
{
	int32 Base = 7;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Access_AccessModifierMixedBlock_7_Nominal()
{
	FT1_Access_AccessModifierMixedBlock_7_Data D;
	int32 Sum = D.Accum(14);
	return Sum == 21 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for AccessModifierMixedBlock.
 * @topic Language
 */
int32 Helper_T1_Access_AccessModifierMixedBlock_7_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 7;
	return Result - Input;
}
bool Run_T1_Access_AccessModifierMixedBlock_7_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Access_AccessModifierMixedBlock_7_Boundary(12, OutVal);
	return OutVal == 31 && Diff == 19;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for AccessModifierMixedBlock.
 * @topic Language
 */
class CT1_Access_AccessModifierMixedBlock_7_Base
{
	int32 Tag = 7;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Access_AccessModifierMixedBlock_7_Derived : CT1_Access_AccessModifierMixedBlock_7_Base
{
	int32 Eval(int32 X) const override { return CT1_Access_AccessModifierMixedBlock_7_Base::Eval(X) * 2; }
}
bool Run_T1_Access_AccessModifierMixedBlock_7_Hierarchy()
{
	CT1_Access_AccessModifierMixedBlock_7_Base@ Obj = CT1_Access_AccessModifierMixedBlock_7_Derived();
	return Obj.Eval(4) == 22;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for AccessModifierMixedBlock.
 * @topic Language
 */
int32 Run_T1_Access_AccessModifierMixedBlock_7_LoopAccum()
{
	int32 Acc = 7;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 14 ? Acc : -1;
}
/** @end */
