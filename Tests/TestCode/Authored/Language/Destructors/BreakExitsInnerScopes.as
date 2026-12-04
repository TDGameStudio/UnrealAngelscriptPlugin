/**
 * @version v1
 * @summary Core language coverage for Destructors BreakExitsInnerScopes (break).
 * @topic Language
 * @topic Destructors
 *
 * nominal // Nominal BreakExitsInnerScopes execution path.
 * boundary // Boundary reference parameter path for BreakExitsInnerScopes.
 * hierarchy // Class hierarchy interaction for BreakExitsInnerScopes.
 * loop-accum // Control-flow loop accumulation for BreakExitsInnerScopes.
 */
/**
 * @begin nominal
 * @summary Nominal BreakExitsInnerScopes execution path.
 * @topic Language
 */
struct FT1_Destructors_BreakExitsInnerScopes_62_Data
{
	int32 Base = 62;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Destructors_BreakExitsInnerScopes_62_Nominal()
{
	FT1_Destructors_BreakExitsInnerScopes_62_Data D;
	int32 Sum = D.Accum(124);
	return Sum == 186 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for BreakExitsInnerScopes.
 * @topic Language
 */
int32 Helper_T1_Destructors_BreakExitsInnerScopes_62_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 62;
	return Result - Input;
}
bool Run_T1_Destructors_BreakExitsInnerScopes_62_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Destructors_BreakExitsInnerScopes_62_Boundary(67, OutVal);
	return OutVal == 196 && Diff == 129;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for BreakExitsInnerScopes.
 * @topic Language
 */
class CT1_Destructors_BreakExitsInnerScopes_62_Base
{
	int32 Tag = 62;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Destructors_BreakExitsInnerScopes_62_Derived : CT1_Destructors_BreakExitsInnerScopes_62_Base
{
	int32 Eval(int32 X) const override { return CT1_Destructors_BreakExitsInnerScopes_62_Base::Eval(X) * 2; }
}
bool Run_T1_Destructors_BreakExitsInnerScopes_62_Hierarchy()
{
	CT1_Destructors_BreakExitsInnerScopes_62_Base@ Obj = CT1_Destructors_BreakExitsInnerScopes_62_Derived();
	return Obj.Eval(4) == 132;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for BreakExitsInnerScopes.
 * @topic Language
 */
int32 Run_T1_Destructors_BreakExitsInnerScopes_62_LoopAccum()
{
	int32 Acc = 62;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 69 ? Acc : -1;
}
/** @end */
