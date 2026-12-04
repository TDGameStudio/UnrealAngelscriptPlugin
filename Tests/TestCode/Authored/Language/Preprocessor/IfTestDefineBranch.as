/**
 * @version v1
 * @summary Core language coverage for Preprocessor IfTestDefineBranch (TEST).
 * @topic Language
 * @topic Preprocessor
 *
 * nominal // Nominal IfTestDefineBranch execution path.
 * boundary // Boundary reference parameter path for IfTestDefineBranch.
 * hierarchy // Class hierarchy interaction for IfTestDefineBranch.
 * loop-accum // Control-flow loop accumulation for IfTestDefineBranch.
 */
/**
 * @begin nominal
 * @summary Nominal IfTestDefineBranch execution path.
 * @topic Language
 */
struct FT1_Preprocessor_IfTestDefineBranch_74_Data
{
	int32 Base = 74;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Preprocessor_IfTestDefineBranch_74_Nominal()
{
	FT1_Preprocessor_IfTestDefineBranch_74_Data D;
	int32 Sum = D.Accum(148);
	return Sum == 222 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for IfTestDefineBranch.
 * @topic Language
 */
int32 Helper_T1_Preprocessor_IfTestDefineBranch_74_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 74;
	return Result - Input;
}
bool Run_T1_Preprocessor_IfTestDefineBranch_74_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Preprocessor_IfTestDefineBranch_74_Boundary(79, OutVal);
	return OutVal == 232 && Diff == 153;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for IfTestDefineBranch.
 * @topic Language
 */
class CT1_Preprocessor_IfTestDefineBranch_74_Base
{
	int32 Tag = 74;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Preprocessor_IfTestDefineBranch_74_Derived : CT1_Preprocessor_IfTestDefineBranch_74_Base
{
	int32 Eval(int32 X) const override { return CT1_Preprocessor_IfTestDefineBranch_74_Base::Eval(X) * 2; }
}
bool Run_T1_Preprocessor_IfTestDefineBranch_74_Hierarchy()
{
	CT1_Preprocessor_IfTestDefineBranch_74_Base@ Obj = CT1_Preprocessor_IfTestDefineBranch_74_Derived();
	return Obj.Eval(4) == 156;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for IfTestDefineBranch.
 * @topic Language
 */
int32 Run_T1_Preprocessor_IfTestDefineBranch_74_LoopAccum()
{
	int32 Acc = 74;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 81 ? Acc : -1;
}
/** @end */
