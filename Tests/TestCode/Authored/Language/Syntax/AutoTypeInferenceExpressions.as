/**
 * @version v1
 * @summary Core language coverage for Syntax AutoTypeInferenceExpressions (auto).
 * @topic Language
 * @topic Syntax
 *
 * nominal // Nominal AutoTypeInferenceExpressions execution path.
 * boundary // Boundary reference parameter path for AutoTypeInferenceExpressions.
 * hierarchy // Class hierarchy interaction for AutoTypeInferenceExpressions.
 * loop-accum // Control-flow loop accumulation for AutoTypeInferenceExpressions.
 */
/**
 * @begin nominal
 * @summary Nominal AutoTypeInferenceExpressions execution path.
 * @topic Language
 */
struct FT1_Syntax_AutoTypeInferenceExpressions_110_Data
{
	int32 Base = 110;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Syntax_AutoTypeInferenceExpressions_110_Nominal()
{
	FT1_Syntax_AutoTypeInferenceExpressions_110_Data D;
	int32 Sum = D.Accum(220);
	return Sum == 330 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for AutoTypeInferenceExpressions.
 * @topic Language
 */
int32 Helper_T1_Syntax_AutoTypeInferenceExpressions_110_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 110;
	return Result - Input;
}
bool Run_T1_Syntax_AutoTypeInferenceExpressions_110_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Syntax_AutoTypeInferenceExpressions_110_Boundary(115, OutVal);
	return OutVal == 340 && Diff == 225;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for AutoTypeInferenceExpressions.
 * @topic Language
 */
class CT1_Syntax_AutoTypeInferenceExpressions_110_Base
{
	int32 Tag = 110;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Syntax_AutoTypeInferenceExpressions_110_Derived : CT1_Syntax_AutoTypeInferenceExpressions_110_Base
{
	int32 Eval(int32 X) const override { return CT1_Syntax_AutoTypeInferenceExpressions_110_Base::Eval(X) * 2; }
}
bool Run_T1_Syntax_AutoTypeInferenceExpressions_110_Hierarchy()
{
	CT1_Syntax_AutoTypeInferenceExpressions_110_Base@ Obj = CT1_Syntax_AutoTypeInferenceExpressions_110_Derived();
	return Obj.Eval(4) == 228;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for AutoTypeInferenceExpressions.
 * @topic Language
 */
int32 Run_T1_Syntax_AutoTypeInferenceExpressions_110_LoopAccum()
{
	int32 Acc = 110;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 117 ? Acc : -1;
}
/** @end */
