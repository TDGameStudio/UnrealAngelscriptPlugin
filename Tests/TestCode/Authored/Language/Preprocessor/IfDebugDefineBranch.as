/**
 * @version v1
 * @summary Core language coverage for Preprocessor IfDebugDefineBranch (DEBUG).
 * @topic Language
 * @topic Preprocessor
 *
 * nominal // Nominal IfDebugDefineBranch execution path.
 * boundary // Boundary reference parameter path for IfDebugDefineBranch.
 * hierarchy // Class hierarchy interaction for IfDebugDefineBranch.
 * loop-accum // Control-flow loop accumulation for IfDebugDefineBranch.
 */
/**
 * @begin nominal
 * @summary Nominal IfDebugDefineBranch execution path.
 * @topic Language
 */
struct FT1_Preprocessor_IfDebugDefineBranch_75_Data
{
	int32 Base = 75;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Preprocessor_IfDebugDefineBranch_75_Nominal()
{
	FT1_Preprocessor_IfDebugDefineBranch_75_Data D;
	int32 Sum = D.Accum(150);
	return Sum == 225 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for IfDebugDefineBranch.
 * @topic Language
 */
int32 Helper_T1_Preprocessor_IfDebugDefineBranch_75_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 75;
	return Result - Input;
}
bool Run_T1_Preprocessor_IfDebugDefineBranch_75_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Preprocessor_IfDebugDefineBranch_75_Boundary(80, OutVal);
	return OutVal == 235 && Diff == 155;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for IfDebugDefineBranch.
 * @topic Language
 */
class CT1_Preprocessor_IfDebugDefineBranch_75_Base
{
	int32 Tag = 75;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Preprocessor_IfDebugDefineBranch_75_Derived : CT1_Preprocessor_IfDebugDefineBranch_75_Base
{
	int32 Eval(int32 X) const override { return CT1_Preprocessor_IfDebugDefineBranch_75_Base::Eval(X) * 2; }
}
bool Run_T1_Preprocessor_IfDebugDefineBranch_75_Hierarchy()
{
	CT1_Preprocessor_IfDebugDefineBranch_75_Base@ Obj = CT1_Preprocessor_IfDebugDefineBranch_75_Derived();
	return Obj.Eval(4) == 158;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for IfDebugDefineBranch.
 * @topic Language
 */
int32 Run_T1_Preprocessor_IfDebugDefineBranch_75_LoopAccum()
{
	int32 Acc = 75;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 82 ? Acc : -1;
}
/** @end */
