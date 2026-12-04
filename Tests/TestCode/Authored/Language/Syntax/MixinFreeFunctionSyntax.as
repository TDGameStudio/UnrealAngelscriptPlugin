/**
 * @version v1
 * @summary Core language coverage for Syntax MixinFreeFunctionSyntax (mixin).
 * @topic Language
 * @topic Syntax
 *
 * nominal // Nominal MixinFreeFunctionSyntax execution path.
 * boundary // Boundary reference parameter path for MixinFreeFunctionSyntax.
 * hierarchy // Class hierarchy interaction for MixinFreeFunctionSyntax.
 * loop-accum // Control-flow loop accumulation for MixinFreeFunctionSyntax.
 */
/**
 * @begin nominal
 * @summary Nominal MixinFreeFunctionSyntax execution path.
 * @topic Language
 */
struct FT1_Syntax_MixinFreeFunctionSyntax_109_Data
{
	int32 Base = 109;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Syntax_MixinFreeFunctionSyntax_109_Nominal()
{
	FT1_Syntax_MixinFreeFunctionSyntax_109_Data D;
	int32 Sum = D.Accum(218);
	return Sum == 327 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for MixinFreeFunctionSyntax.
 * @topic Language
 */
int32 Helper_T1_Syntax_MixinFreeFunctionSyntax_109_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 109;
	return Result - Input;
}
bool Run_T1_Syntax_MixinFreeFunctionSyntax_109_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Syntax_MixinFreeFunctionSyntax_109_Boundary(114, OutVal);
	return OutVal == 337 && Diff == 223;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for MixinFreeFunctionSyntax.
 * @topic Language
 */
class CT1_Syntax_MixinFreeFunctionSyntax_109_Base
{
	int32 Tag = 109;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Syntax_MixinFreeFunctionSyntax_109_Derived : CT1_Syntax_MixinFreeFunctionSyntax_109_Base
{
	int32 Eval(int32 X) const override { return CT1_Syntax_MixinFreeFunctionSyntax_109_Base::Eval(X) * 2; }
}
bool Run_T1_Syntax_MixinFreeFunctionSyntax_109_Hierarchy()
{
	CT1_Syntax_MixinFreeFunctionSyntax_109_Base@ Obj = CT1_Syntax_MixinFreeFunctionSyntax_109_Derived();
	return Obj.Eval(4) == 226;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for MixinFreeFunctionSyntax.
 * @topic Language
 */
int32 Run_T1_Syntax_MixinFreeFunctionSyntax_109_LoopAccum()
{
	int32 Acc = 109;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 116 ? Acc : -1;
}
/** @end */
