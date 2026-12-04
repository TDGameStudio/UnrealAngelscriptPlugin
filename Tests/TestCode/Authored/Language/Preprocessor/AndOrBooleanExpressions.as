/**
 * @version v1
 * @summary Core language coverage for Preprocessor AndOrBooleanExpressions (bool).
 * @topic Language
 * @topic Preprocessor
 *
 * nominal // Nominal AndOrBooleanExpressions execution path.
 * boundary // Boundary reference parameter path for AndOrBooleanExpressions.
 * hierarchy // Class hierarchy interaction for AndOrBooleanExpressions.
 * loop-accum // Control-flow loop accumulation for AndOrBooleanExpressions.
 */
/**
 * @begin nominal
 * @summary Nominal AndOrBooleanExpressions execution path.
 * @topic Language
 */
struct FT1_Preprocessor_AndOrBooleanExpressions_79_Data
{
	int32 Base = 79;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Preprocessor_AndOrBooleanExpressions_79_Nominal()
{
	FT1_Preprocessor_AndOrBooleanExpressions_79_Data D;
	int32 Sum = D.Accum(158);
	return Sum == 237 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for AndOrBooleanExpressions.
 * @topic Language
 */
int32 Helper_T1_Preprocessor_AndOrBooleanExpressions_79_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 79;
	return Result - Input;
}
bool Run_T1_Preprocessor_AndOrBooleanExpressions_79_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Preprocessor_AndOrBooleanExpressions_79_Boundary(84, OutVal);
	return OutVal == 247 && Diff == 163;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for AndOrBooleanExpressions.
 * @topic Language
 */
class CT1_Preprocessor_AndOrBooleanExpressions_79_Base
{
	int32 Tag = 79;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Preprocessor_AndOrBooleanExpressions_79_Derived : CT1_Preprocessor_AndOrBooleanExpressions_79_Base
{
	int32 Eval(int32 X) const override { return CT1_Preprocessor_AndOrBooleanExpressions_79_Base::Eval(X) * 2; }
}
bool Run_T1_Preprocessor_AndOrBooleanExpressions_79_Hierarchy()
{
	CT1_Preprocessor_AndOrBooleanExpressions_79_Base@ Obj = CT1_Preprocessor_AndOrBooleanExpressions_79_Derived();
	return Obj.Eval(4) == 166;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for AndOrBooleanExpressions.
 * @topic Language
 */
int32 Run_T1_Preprocessor_AndOrBooleanExpressions_79_LoopAccum()
{
	int32 Acc = 79;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 86 ? Acc : -1;
}
/** @end */
