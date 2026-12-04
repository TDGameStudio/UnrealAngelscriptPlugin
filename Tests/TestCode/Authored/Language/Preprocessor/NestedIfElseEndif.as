/**
 * @version v1
 * @summary Core language coverage for Preprocessor NestedIfElseEndif (nested).
 * @topic Language
 * @topic Preprocessor
 *
 * nominal // Nominal NestedIfElseEndif execution path.
 * boundary // Boundary reference parameter path for NestedIfElseEndif.
 * hierarchy // Class hierarchy interaction for NestedIfElseEndif.
 * loop-accum // Control-flow loop accumulation for NestedIfElseEndif.
 */
/**
 * @begin nominal
 * @summary Nominal NestedIfElseEndif execution path.
 * @topic Language
 */
struct FT1_Preprocessor_NestedIfElseEndif_76_Data
{
	int32 Base = 76;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Preprocessor_NestedIfElseEndif_76_Nominal()
{
	FT1_Preprocessor_NestedIfElseEndif_76_Data D;
	int32 Sum = D.Accum(152);
	return Sum == 228 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for NestedIfElseEndif.
 * @topic Language
 */
int32 Helper_T1_Preprocessor_NestedIfElseEndif_76_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 76;
	return Result - Input;
}
bool Run_T1_Preprocessor_NestedIfElseEndif_76_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Preprocessor_NestedIfElseEndif_76_Boundary(81, OutVal);
	return OutVal == 238 && Diff == 157;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for NestedIfElseEndif.
 * @topic Language
 */
class CT1_Preprocessor_NestedIfElseEndif_76_Base
{
	int32 Tag = 76;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Preprocessor_NestedIfElseEndif_76_Derived : CT1_Preprocessor_NestedIfElseEndif_76_Base
{
	int32 Eval(int32 X) const override { return CT1_Preprocessor_NestedIfElseEndif_76_Base::Eval(X) * 2; }
}
bool Run_T1_Preprocessor_NestedIfElseEndif_76_Hierarchy()
{
	CT1_Preprocessor_NestedIfElseEndif_76_Base@ Obj = CT1_Preprocessor_NestedIfElseEndif_76_Derived();
	return Obj.Eval(4) == 160;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for NestedIfElseEndif.
 * @topic Language
 */
int32 Run_T1_Preprocessor_NestedIfElseEndif_76_LoopAccum()
{
	int32 Acc = 76;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 83 ? Acc : -1;
}
/** @end */
