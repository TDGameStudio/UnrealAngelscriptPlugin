/**
 * @version v1
 * @summary Core language coverage for Access AccessOverloadedConstNonConst (int32 Slot = 8;).
 * @topic Language
 * @topic Access
 *
 * nominal // Nominal AccessOverloadedConstNonConst execution path.
 * boundary // Boundary reference parameter path for AccessOverloadedConstNonConst.
 * hierarchy // Class hierarchy interaction for AccessOverloadedConstNonConst.
 * loop-accum // Control-flow loop accumulation for AccessOverloadedConstNonConst.
 */
/**
 * @begin nominal
 * @summary Nominal AccessOverloadedConstNonConst execution path.
 * @topic Language
 */
struct FT1_Access_AccessOverloadedConstNonConst_12_Data
{
	int32 Base = 12;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Access_AccessOverloadedConstNonConst_12_Nominal()
{
	FT1_Access_AccessOverloadedConstNonConst_12_Data D;
	int32 Sum = D.Accum(24);
	return Sum == 36 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for AccessOverloadedConstNonConst.
 * @topic Language
 */
int32 Helper_T1_Access_AccessOverloadedConstNonConst_12_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 12;
	return Result - Input;
}
bool Run_T1_Access_AccessOverloadedConstNonConst_12_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Access_AccessOverloadedConstNonConst_12_Boundary(17, OutVal);
	return OutVal == 46 && Diff == 29;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for AccessOverloadedConstNonConst.
 * @topic Language
 */
class CT1_Access_AccessOverloadedConstNonConst_12_Base
{
	int32 Tag = 12;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Access_AccessOverloadedConstNonConst_12_Derived : CT1_Access_AccessOverloadedConstNonConst_12_Base
{
	int32 Eval(int32 X) const override { return CT1_Access_AccessOverloadedConstNonConst_12_Base::Eval(X) * 2; }
}
bool Run_T1_Access_AccessOverloadedConstNonConst_12_Hierarchy()
{
	CT1_Access_AccessOverloadedConstNonConst_12_Base@ Obj = CT1_Access_AccessOverloadedConstNonConst_12_Derived();
	return Obj.Eval(4) == 32;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for AccessOverloadedConstNonConst.
 * @topic Language
 */
int32 Run_T1_Access_AccessOverloadedConstNonConst_12_LoopAccum()
{
	int32 Acc = 12;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 19 ? Acc : -1;
}
/** @end */
