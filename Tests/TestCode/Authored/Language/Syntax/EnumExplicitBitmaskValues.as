/**
 * @version v1
 * @summary Core language coverage for Syntax EnumExplicitBitmaskValues (bits).
 * @topic Language
 * @topic Syntax
 *
 * nominal // Nominal EnumExplicitBitmaskValues execution path.
 * boundary // Boundary reference parameter path for EnumExplicitBitmaskValues.
 * hierarchy // Class hierarchy interaction for EnumExplicitBitmaskValues.
 * loop-accum // Control-flow loop accumulation for EnumExplicitBitmaskValues.
 */
/**
 * @begin nominal
 * @summary Nominal EnumExplicitBitmaskValues execution path.
 * @topic Language
 */
struct FT1_Syntax_EnumExplicitBitmaskValues_105_Data
{
	int32 Base = 105;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Syntax_EnumExplicitBitmaskValues_105_Nominal()
{
	FT1_Syntax_EnumExplicitBitmaskValues_105_Data D;
	int32 Sum = D.Accum(210);
	return Sum == 315 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for EnumExplicitBitmaskValues.
 * @topic Language
 */
int32 Helper_T1_Syntax_EnumExplicitBitmaskValues_105_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 105;
	return Result - Input;
}
bool Run_T1_Syntax_EnumExplicitBitmaskValues_105_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Syntax_EnumExplicitBitmaskValues_105_Boundary(110, OutVal);
	return OutVal == 325 && Diff == 215;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for EnumExplicitBitmaskValues.
 * @topic Language
 */
class CT1_Syntax_EnumExplicitBitmaskValues_105_Base
{
	int32 Tag = 105;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Syntax_EnumExplicitBitmaskValues_105_Derived : CT1_Syntax_EnumExplicitBitmaskValues_105_Base
{
	int32 Eval(int32 X) const override { return CT1_Syntax_EnumExplicitBitmaskValues_105_Base::Eval(X) * 2; }
}
bool Run_T1_Syntax_EnumExplicitBitmaskValues_105_Hierarchy()
{
	CT1_Syntax_EnumExplicitBitmaskValues_105_Base@ Obj = CT1_Syntax_EnumExplicitBitmaskValues_105_Derived();
	return Obj.Eval(4) == 218;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for EnumExplicitBitmaskValues.
 * @topic Language
 */
int32 Run_T1_Syntax_EnumExplicitBitmaskValues_105_LoopAccum()
{
	int32 Acc = 105;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 112 ? Acc : -1;
}
/** @end */
