/**
 * @version v1
 * @summary Core language coverage for Preprocessor LineContinuationAndComments (comment).
 * @topic Language
 * @topic Preprocessor
 *
 * nominal // Nominal LineContinuationAndComments execution path.
 * boundary // Boundary reference parameter path for LineContinuationAndComments.
 * hierarchy // Class hierarchy interaction for LineContinuationAndComments.
 * loop-accum // Control-flow loop accumulation for LineContinuationAndComments.
 */
/**
 * @begin nominal
 * @summary Nominal LineContinuationAndComments execution path.
 * @topic Language
 */
struct FT1_Preprocessor_LineContinuationAndComments_84_Data
{
	int32 Base = 84;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Preprocessor_LineContinuationAndComments_84_Nominal()
{
	FT1_Preprocessor_LineContinuationAndComments_84_Data D;
	int32 Sum = D.Accum(168);
	return Sum == 252 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for LineContinuationAndComments.
 * @topic Language
 */
int32 Helper_T1_Preprocessor_LineContinuationAndComments_84_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 84;
	return Result - Input;
}
bool Run_T1_Preprocessor_LineContinuationAndComments_84_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Preprocessor_LineContinuationAndComments_84_Boundary(89, OutVal);
	return OutVal == 262 && Diff == 173;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for LineContinuationAndComments.
 * @topic Language
 */
class CT1_Preprocessor_LineContinuationAndComments_84_Base
{
	int32 Tag = 84;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Preprocessor_LineContinuationAndComments_84_Derived : CT1_Preprocessor_LineContinuationAndComments_84_Base
{
	int32 Eval(int32 X) const override { return CT1_Preprocessor_LineContinuationAndComments_84_Base::Eval(X) * 2; }
}
bool Run_T1_Preprocessor_LineContinuationAndComments_84_Hierarchy()
{
	CT1_Preprocessor_LineContinuationAndComments_84_Base@ Obj = CT1_Preprocessor_LineContinuationAndComments_84_Derived();
	return Obj.Eval(4) == 176;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for LineContinuationAndComments.
 * @topic Language
 */
int32 Run_T1_Preprocessor_LineContinuationAndComments_84_LoopAccum()
{
	int32 Acc = 84;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 91 ? Acc : -1;
}
/** @end */
