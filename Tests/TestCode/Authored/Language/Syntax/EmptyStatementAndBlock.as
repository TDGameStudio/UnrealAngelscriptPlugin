/**
 * @version v1
 * @summary Core language coverage for Syntax EmptyStatementAndBlock (empty).
 * @topic Language
 * @topic Syntax
 *
 * nominal // Nominal EmptyStatementAndBlock execution path.
 * boundary // Boundary reference parameter path for EmptyStatementAndBlock.
 * hierarchy // Class hierarchy interaction for EmptyStatementAndBlock.
 * loop-accum // Control-flow loop accumulation for EmptyStatementAndBlock.
 */
/**
 * @begin nominal
 * @summary Nominal EmptyStatementAndBlock execution path.
 * @topic Language
 */
struct FT1_Syntax_EmptyStatementAndBlock_114_Data
{
	int32 Base = 114;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Syntax_EmptyStatementAndBlock_114_Nominal()
{
	FT1_Syntax_EmptyStatementAndBlock_114_Data D;
	int32 Sum = D.Accum(228);
	return Sum == 342 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for EmptyStatementAndBlock.
 * @topic Language
 */
int32 Helper_T1_Syntax_EmptyStatementAndBlock_114_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 114;
	return Result - Input;
}
bool Run_T1_Syntax_EmptyStatementAndBlock_114_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Syntax_EmptyStatementAndBlock_114_Boundary(119, OutVal);
	return OutVal == 352 && Diff == 233;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for EmptyStatementAndBlock.
 * @topic Language
 */
class CT1_Syntax_EmptyStatementAndBlock_114_Base
{
	int32 Tag = 114;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Syntax_EmptyStatementAndBlock_114_Derived : CT1_Syntax_EmptyStatementAndBlock_114_Base
{
	int32 Eval(int32 X) const override { return CT1_Syntax_EmptyStatementAndBlock_114_Base::Eval(X) * 2; }
}
bool Run_T1_Syntax_EmptyStatementAndBlock_114_Hierarchy()
{
	CT1_Syntax_EmptyStatementAndBlock_114_Base@ Obj = CT1_Syntax_EmptyStatementAndBlock_114_Derived();
	return Obj.Eval(4) == 236;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for EmptyStatementAndBlock.
 * @topic Language
 */
int32 Run_T1_Syntax_EmptyStatementAndBlock_114_LoopAccum()
{
	int32 Acc = 114;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 121 ? Acc : -1;
}
/** @end */
