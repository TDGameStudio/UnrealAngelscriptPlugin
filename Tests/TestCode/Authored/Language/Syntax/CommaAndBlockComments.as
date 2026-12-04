/**
 * @version v1
 * @summary Core language coverage for Syntax CommaAndBlockComments (comment).
 * @topic Language
 * @topic Syntax
 *
 * nominal // Nominal CommaAndBlockComments execution path.
 * boundary // Boundary reference parameter path for CommaAndBlockComments.
 * hierarchy // Class hierarchy interaction for CommaAndBlockComments.
 * loop-accum // Control-flow loop accumulation for CommaAndBlockComments.
 */
/**
 * @begin nominal
 * @summary Nominal CommaAndBlockComments execution path.
 * @topic Language
 */
struct FT1_Syntax_CommaAndBlockComments_113_Data
{
	int32 Base = 113;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Syntax_CommaAndBlockComments_113_Nominal()
{
	FT1_Syntax_CommaAndBlockComments_113_Data D;
	int32 Sum = D.Accum(226);
	return Sum == 339 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for CommaAndBlockComments.
 * @topic Language
 */
int32 Helper_T1_Syntax_CommaAndBlockComments_113_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 113;
	return Result - Input;
}
bool Run_T1_Syntax_CommaAndBlockComments_113_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Syntax_CommaAndBlockComments_113_Boundary(118, OutVal);
	return OutVal == 349 && Diff == 231;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for CommaAndBlockComments.
 * @topic Language
 */
class CT1_Syntax_CommaAndBlockComments_113_Base
{
	int32 Tag = 113;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Syntax_CommaAndBlockComments_113_Derived : CT1_Syntax_CommaAndBlockComments_113_Base
{
	int32 Eval(int32 X) const override { return CT1_Syntax_CommaAndBlockComments_113_Base::Eval(X) * 2; }
}
bool Run_T1_Syntax_CommaAndBlockComments_113_Hierarchy()
{
	CT1_Syntax_CommaAndBlockComments_113_Base@ Obj = CT1_Syntax_CommaAndBlockComments_113_Derived();
	return Obj.Eval(4) == 234;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for CommaAndBlockComments.
 * @topic Language
 */
int32 Run_T1_Syntax_CommaAndBlockComments_113_LoopAccum()
{
	int32 Acc = 113;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 120 ? Acc : -1;
}
/** @end */
