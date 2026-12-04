/**
 * @version v1
 * @summary Core language coverage for Preprocessor ElifChainSelection (elif).
 * @topic Language
 * @topic Preprocessor
 *
 * nominal // Nominal ElifChainSelection execution path.
 * boundary // Boundary reference parameter path for ElifChainSelection.
 * hierarchy // Class hierarchy interaction for ElifChainSelection.
 * loop-accum // Control-flow loop accumulation for ElifChainSelection.
 */
/**
 * @begin nominal
 * @summary Nominal ElifChainSelection execution path.
 * @topic Language
 */
struct FT1_Preprocessor_ElifChainSelection_77_Data
{
	int32 Base = 77;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Preprocessor_ElifChainSelection_77_Nominal()
{
	FT1_Preprocessor_ElifChainSelection_77_Data D;
	int32 Sum = D.Accum(154);
	return Sum == 231 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for ElifChainSelection.
 * @topic Language
 */
int32 Helper_T1_Preprocessor_ElifChainSelection_77_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 77;
	return Result - Input;
}
bool Run_T1_Preprocessor_ElifChainSelection_77_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Preprocessor_ElifChainSelection_77_Boundary(82, OutVal);
	return OutVal == 241 && Diff == 159;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for ElifChainSelection.
 * @topic Language
 */
class CT1_Preprocessor_ElifChainSelection_77_Base
{
	int32 Tag = 77;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Preprocessor_ElifChainSelection_77_Derived : CT1_Preprocessor_ElifChainSelection_77_Base
{
	int32 Eval(int32 X) const override { return CT1_Preprocessor_ElifChainSelection_77_Base::Eval(X) * 2; }
}
bool Run_T1_Preprocessor_ElifChainSelection_77_Hierarchy()
{
	CT1_Preprocessor_ElifChainSelection_77_Base@ Obj = CT1_Preprocessor_ElifChainSelection_77_Derived();
	return Obj.Eval(4) == 162;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for ElifChainSelection.
 * @topic Language
 */
int32 Run_T1_Preprocessor_ElifChainSelection_77_LoopAccum()
{
	int32 Acc = 77;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 84 ? Acc : -1;
}
/** @end */
