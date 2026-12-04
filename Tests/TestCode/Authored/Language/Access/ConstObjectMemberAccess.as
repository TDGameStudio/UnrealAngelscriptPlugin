/**
 * @version v1
 * @summary Core language coverage for Access ConstObjectMemberAccess (int32 ReadOnly = 44;).
 * @topic Language
 * @topic Access
 *
 * nominal // Nominal ConstObjectMemberAccess execution path.
 * boundary // Boundary reference parameter path for ConstObjectMemberAccess.
 * hierarchy // Class hierarchy interaction for ConstObjectMemberAccess.
 * loop-accum // Control-flow loop accumulation for ConstObjectMemberAccess.
 */
/**
 * @begin nominal
 * @summary Nominal ConstObjectMemberAccess execution path.
 * @topic Language
 */
struct FT1_Access_ConstObjectMemberAccess_8_Data
{
	int32 Base = 8;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Access_ConstObjectMemberAccess_8_Nominal()
{
	FT1_Access_ConstObjectMemberAccess_8_Data D;
	int32 Sum = D.Accum(16);
	return Sum == 24 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for ConstObjectMemberAccess.
 * @topic Language
 */
int32 Helper_T1_Access_ConstObjectMemberAccess_8_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 8;
	return Result - Input;
}
bool Run_T1_Access_ConstObjectMemberAccess_8_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Access_ConstObjectMemberAccess_8_Boundary(13, OutVal);
	return OutVal == 34 && Diff == 21;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for ConstObjectMemberAccess.
 * @topic Language
 */
class CT1_Access_ConstObjectMemberAccess_8_Base
{
	int32 Tag = 8;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Access_ConstObjectMemberAccess_8_Derived : CT1_Access_ConstObjectMemberAccess_8_Base
{
	int32 Eval(int32 X) const override { return CT1_Access_ConstObjectMemberAccess_8_Base::Eval(X) * 2; }
}
bool Run_T1_Access_ConstObjectMemberAccess_8_Hierarchy()
{
	CT1_Access_ConstObjectMemberAccess_8_Base@ Obj = CT1_Access_ConstObjectMemberAccess_8_Derived();
	return Obj.Eval(4) == 24;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for ConstObjectMemberAccess.
 * @topic Language
 */
int32 Run_T1_Access_ConstObjectMemberAccess_8_LoopAccum()
{
	int32 Acc = 8;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 15 ? Acc : -1;
}
/** @end */
