/**
 * @version v1
 * @summary Core language coverage for Destructors TernarySelectedBranchTemp (ternary).
 * @topic Language
 * @topic Destructors
 *
 * nominal // Nominal TernarySelectedBranchTemp execution path.
 * boundary // Boundary reference parameter path for TernarySelectedBranchTemp.
 * hierarchy // Class hierarchy interaction for TernarySelectedBranchTemp.
 * loop-accum // Control-flow loop accumulation for TernarySelectedBranchTemp.
 */
/**
 * @begin nominal
 * @summary Nominal TernarySelectedBranchTemp execution path.
 * @topic Language
 */
struct FT1_Destructors_TernarySelectedBranchTemp_69_Data
{
	int32 Base = 69;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Destructors_TernarySelectedBranchTemp_69_Nominal()
{
	FT1_Destructors_TernarySelectedBranchTemp_69_Data D;
	int32 Sum = D.Accum(138);
	return Sum == 207 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for TernarySelectedBranchTemp.
 * @topic Language
 */
int32 Helper_T1_Destructors_TernarySelectedBranchTemp_69_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 69;
	return Result - Input;
}
bool Run_T1_Destructors_TernarySelectedBranchTemp_69_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Destructors_TernarySelectedBranchTemp_69_Boundary(74, OutVal);
	return OutVal == 217 && Diff == 143;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for TernarySelectedBranchTemp.
 * @topic Language
 */
class CT1_Destructors_TernarySelectedBranchTemp_69_Base
{
	int32 Tag = 69;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Destructors_TernarySelectedBranchTemp_69_Derived : CT1_Destructors_TernarySelectedBranchTemp_69_Base
{
	int32 Eval(int32 X) const override { return CT1_Destructors_TernarySelectedBranchTemp_69_Base::Eval(X) * 2; }
}
bool Run_T1_Destructors_TernarySelectedBranchTemp_69_Hierarchy()
{
	CT1_Destructors_TernarySelectedBranchTemp_69_Base@ Obj = CT1_Destructors_TernarySelectedBranchTemp_69_Derived();
	return Obj.Eval(4) == 146;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for TernarySelectedBranchTemp.
 * @topic Language
 */
int32 Run_T1_Destructors_TernarySelectedBranchTemp_69_LoopAccum()
{
	int32 Acc = 69;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 76 ? Acc : -1;
}
/** @end */
