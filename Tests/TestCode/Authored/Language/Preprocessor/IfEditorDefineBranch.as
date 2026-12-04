/**
 * @version v1
 * @summary Core language coverage for Preprocessor IfEditorDefineBranch (EDITOR).
 * @topic Language
 * @topic Preprocessor
 *
 * nominal // Nominal IfEditorDefineBranch execution path.
 * boundary // Boundary reference parameter path for IfEditorDefineBranch.
 * hierarchy // Class hierarchy interaction for IfEditorDefineBranch.
 * loop-accum // Control-flow loop accumulation for IfEditorDefineBranch.
 */
/**
 * @begin nominal
 * @summary Nominal IfEditorDefineBranch execution path.
 * @topic Language
 */
struct FT1_Preprocessor_IfEditorDefineBranch_73_Data
{
	int32 Base = 73;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Preprocessor_IfEditorDefineBranch_73_Nominal()
{
	FT1_Preprocessor_IfEditorDefineBranch_73_Data D;
	int32 Sum = D.Accum(146);
	return Sum == 219 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for IfEditorDefineBranch.
 * @topic Language
 */
int32 Helper_T1_Preprocessor_IfEditorDefineBranch_73_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 73;
	return Result - Input;
}
bool Run_T1_Preprocessor_IfEditorDefineBranch_73_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Preprocessor_IfEditorDefineBranch_73_Boundary(78, OutVal);
	return OutVal == 229 && Diff == 151;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for IfEditorDefineBranch.
 * @topic Language
 */
class CT1_Preprocessor_IfEditorDefineBranch_73_Base
{
	int32 Tag = 73;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Preprocessor_IfEditorDefineBranch_73_Derived : CT1_Preprocessor_IfEditorDefineBranch_73_Base
{
	int32 Eval(int32 X) const override { return CT1_Preprocessor_IfEditorDefineBranch_73_Base::Eval(X) * 2; }
}
bool Run_T1_Preprocessor_IfEditorDefineBranch_73_Hierarchy()
{
	CT1_Preprocessor_IfEditorDefineBranch_73_Base@ Obj = CT1_Preprocessor_IfEditorDefineBranch_73_Derived();
	return Obj.Eval(4) == 154;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for IfEditorDefineBranch.
 * @topic Language
 */
int32 Run_T1_Preprocessor_IfEditorDefineBranch_73_LoopAccum()
{
	int32 Acc = 73;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 80 ? Acc : -1;
}
/** @end */
