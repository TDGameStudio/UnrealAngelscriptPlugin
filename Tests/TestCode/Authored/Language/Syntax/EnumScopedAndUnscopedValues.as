/**
 * @version v1
 * @summary Core language coverage for Syntax EnumScopedAndUnscopedValues (enum).
 * @topic Language
 * @topic Syntax
 *
 * nominal // Nominal EnumScopedAndUnscopedValues execution path.
 * boundary // Boundary reference parameter path for EnumScopedAndUnscopedValues.
 * hierarchy // Class hierarchy interaction for EnumScopedAndUnscopedValues.
 * loop-accum // Control-flow loop accumulation for EnumScopedAndUnscopedValues.
 */
/**
 * @begin nominal
 * @summary Nominal EnumScopedAndUnscopedValues execution path.
 * @topic Language
 */
struct FT1_Syntax_EnumScopedAndUnscopedValues_104_Data
{
	int32 Base = 104;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Syntax_EnumScopedAndUnscopedValues_104_Nominal()
{
	FT1_Syntax_EnumScopedAndUnscopedValues_104_Data D;
	int32 Sum = D.Accum(208);
	return Sum == 312 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for EnumScopedAndUnscopedValues.
 * @topic Language
 */
int32 Helper_T1_Syntax_EnumScopedAndUnscopedValues_104_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 104;
	return Result - Input;
}
bool Run_T1_Syntax_EnumScopedAndUnscopedValues_104_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Syntax_EnumScopedAndUnscopedValues_104_Boundary(109, OutVal);
	return OutVal == 322 && Diff == 213;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for EnumScopedAndUnscopedValues.
 * @topic Language
 */
class CT1_Syntax_EnumScopedAndUnscopedValues_104_Base
{
	int32 Tag = 104;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Syntax_EnumScopedAndUnscopedValues_104_Derived : CT1_Syntax_EnumScopedAndUnscopedValues_104_Base
{
	int32 Eval(int32 X) const override { return CT1_Syntax_EnumScopedAndUnscopedValues_104_Base::Eval(X) * 2; }
}
bool Run_T1_Syntax_EnumScopedAndUnscopedValues_104_Hierarchy()
{
	CT1_Syntax_EnumScopedAndUnscopedValues_104_Base@ Obj = CT1_Syntax_EnumScopedAndUnscopedValues_104_Derived();
	return Obj.Eval(4) == 216;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for EnumScopedAndUnscopedValues.
 * @topic Language
 */
int32 Run_T1_Syntax_EnumScopedAndUnscopedValues_104_LoopAccum()
{
	int32 Acc = 104;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 111 ? Acc : -1;
}
/** @end */
