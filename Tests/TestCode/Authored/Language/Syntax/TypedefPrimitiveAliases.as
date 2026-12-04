/**
 * @version v1
 * @summary Core language coverage for Syntax TypedefPrimitiveAliases (typedef).
 * @topic Language
 * @topic Syntax
 *
 * nominal // Nominal TypedefPrimitiveAliases execution path.
 * boundary // Boundary reference parameter path for TypedefPrimitiveAliases.
 * hierarchy // Class hierarchy interaction for TypedefPrimitiveAliases.
 * loop-accum // Control-flow loop accumulation for TypedefPrimitiveAliases.
 */
/**
 * @begin nominal
 * @summary Nominal TypedefPrimitiveAliases execution path.
 * @topic Language
 */
struct FT1_Syntax_TypedefPrimitiveAliases_103_Data
{
	int32 Base = 103;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Syntax_TypedefPrimitiveAliases_103_Nominal()
{
	FT1_Syntax_TypedefPrimitiveAliases_103_Data D;
	int32 Sum = D.Accum(206);
	return Sum == 309 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for TypedefPrimitiveAliases.
 * @topic Language
 */
int32 Helper_T1_Syntax_TypedefPrimitiveAliases_103_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 103;
	return Result - Input;
}
bool Run_T1_Syntax_TypedefPrimitiveAliases_103_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Syntax_TypedefPrimitiveAliases_103_Boundary(108, OutVal);
	return OutVal == 319 && Diff == 211;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for TypedefPrimitiveAliases.
 * @topic Language
 */
class CT1_Syntax_TypedefPrimitiveAliases_103_Base
{
	int32 Tag = 103;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Syntax_TypedefPrimitiveAliases_103_Derived : CT1_Syntax_TypedefPrimitiveAliases_103_Base
{
	int32 Eval(int32 X) const override { return CT1_Syntax_TypedefPrimitiveAliases_103_Base::Eval(X) * 2; }
}
bool Run_T1_Syntax_TypedefPrimitiveAliases_103_Hierarchy()
{
	CT1_Syntax_TypedefPrimitiveAliases_103_Base@ Obj = CT1_Syntax_TypedefPrimitiveAliases_103_Derived();
	return Obj.Eval(4) == 214;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for TypedefPrimitiveAliases.
 * @topic Language
 */
int32 Run_T1_Syntax_TypedefPrimitiveAliases_103_LoopAccum()
{
	int32 Acc = 103;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 110 ? Acc : -1;
}
/** @end */
