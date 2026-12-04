/**
 * @version v1
 * @summary Core language coverage for Syntax FinalMethodPreventsOverride (final).
 * @topic Language
 * @topic Syntax
 *
 * nominal // Nominal FinalMethodPreventsOverride execution path.
 * boundary // Boundary reference parameter path for FinalMethodPreventsOverride.
 * hierarchy // Class hierarchy interaction for FinalMethodPreventsOverride.
 * loop-accum // Control-flow loop accumulation for FinalMethodPreventsOverride.
 */
/**
 * @begin nominal
 * @summary Nominal FinalMethodPreventsOverride execution path.
 * @topic Language
 */
struct FT1_Syntax_FinalMethodPreventsOverride_108_Data
{
	int32 Base = 108;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Syntax_FinalMethodPreventsOverride_108_Nominal()
{
	FT1_Syntax_FinalMethodPreventsOverride_108_Data D;
	int32 Sum = D.Accum(216);
	return Sum == 324 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for FinalMethodPreventsOverride.
 * @topic Language
 */
int32 Helper_T1_Syntax_FinalMethodPreventsOverride_108_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 108;
	return Result - Input;
}
bool Run_T1_Syntax_FinalMethodPreventsOverride_108_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Syntax_FinalMethodPreventsOverride_108_Boundary(113, OutVal);
	return OutVal == 334 && Diff == 221;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for FinalMethodPreventsOverride.
 * @topic Language
 */
class CT1_Syntax_FinalMethodPreventsOverride_108_Base
{
	int32 Tag = 108;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Syntax_FinalMethodPreventsOverride_108_Derived : CT1_Syntax_FinalMethodPreventsOverride_108_Base
{
	int32 Eval(int32 X) const override { return CT1_Syntax_FinalMethodPreventsOverride_108_Base::Eval(X) * 2; }
}
bool Run_T1_Syntax_FinalMethodPreventsOverride_108_Hierarchy()
{
	CT1_Syntax_FinalMethodPreventsOverride_108_Base@ Obj = CT1_Syntax_FinalMethodPreventsOverride_108_Derived();
	return Obj.Eval(4) == 224;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for FinalMethodPreventsOverride.
 * @topic Language
 */
int32 Run_T1_Syntax_FinalMethodPreventsOverride_108_LoopAccum()
{
	int32 Acc = 108;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 115 ? Acc : -1;
}
/** @end */
