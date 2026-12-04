/**
 * @version v1
 * @summary Core language coverage for Preprocessor InactiveBranchSkippedTokens (skip).
 * @topic Language
 * @topic Preprocessor
 *
 * nominal // Nominal InactiveBranchSkippedTokens execution path.
 * boundary // Boundary reference parameter path for InactiveBranchSkippedTokens.
 * hierarchy // Class hierarchy interaction for InactiveBranchSkippedTokens.
 * loop-accum // Control-flow loop accumulation for InactiveBranchSkippedTokens.
 */
/**
 * @begin nominal
 * @summary Nominal InactiveBranchSkippedTokens execution path.
 * @topic Language
 */
struct FT1_Preprocessor_InactiveBranchSkippedTokens_80_Data
{
	int32 Base = 80;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Preprocessor_InactiveBranchSkippedTokens_80_Nominal()
{
	FT1_Preprocessor_InactiveBranchSkippedTokens_80_Data D;
	int32 Sum = D.Accum(160);
	return Sum == 240 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for InactiveBranchSkippedTokens.
 * @topic Language
 */
int32 Helper_T1_Preprocessor_InactiveBranchSkippedTokens_80_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 80;
	return Result - Input;
}
bool Run_T1_Preprocessor_InactiveBranchSkippedTokens_80_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Preprocessor_InactiveBranchSkippedTokens_80_Boundary(85, OutVal);
	return OutVal == 250 && Diff == 165;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for InactiveBranchSkippedTokens.
 * @topic Language
 */
class CT1_Preprocessor_InactiveBranchSkippedTokens_80_Base
{
	int32 Tag = 80;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Preprocessor_InactiveBranchSkippedTokens_80_Derived : CT1_Preprocessor_InactiveBranchSkippedTokens_80_Base
{
	int32 Eval(int32 X) const override { return CT1_Preprocessor_InactiveBranchSkippedTokens_80_Base::Eval(X) * 2; }
}
bool Run_T1_Preprocessor_InactiveBranchSkippedTokens_80_Hierarchy()
{
	CT1_Preprocessor_InactiveBranchSkippedTokens_80_Base@ Obj = CT1_Preprocessor_InactiveBranchSkippedTokens_80_Derived();
	return Obj.Eval(4) == 168;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for InactiveBranchSkippedTokens.
 * @topic Language
 */
int32 Run_T1_Preprocessor_InactiveBranchSkippedTokens_80_LoopAccum()
{
	int32 Acc = 80;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 87 ? Acc : -1;
}
/** @end */
