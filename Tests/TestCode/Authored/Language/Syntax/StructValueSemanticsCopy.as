/**
 * @version v1
 * @summary Core language coverage for Syntax StructValueSemanticsCopy (struct).
 * @topic Language
 * @topic Syntax
 *
 * nominal // Nominal StructValueSemanticsCopy execution path.
 * boundary // Boundary reference parameter path for StructValueSemanticsCopy.
 * hierarchy // Class hierarchy interaction for StructValueSemanticsCopy.
 * loop-accum // Control-flow loop accumulation for StructValueSemanticsCopy.
 */
/**
 * @begin nominal
 * @summary Nominal StructValueSemanticsCopy execution path.
 * @topic Language
 */
struct FT1_Syntax_StructValueSemanticsCopy_106_Data
{
	int32 Base = 106;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Syntax_StructValueSemanticsCopy_106_Nominal()
{
	FT1_Syntax_StructValueSemanticsCopy_106_Data D;
	int32 Sum = D.Accum(212);
	return Sum == 318 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for StructValueSemanticsCopy.
 * @topic Language
 */
int32 Helper_T1_Syntax_StructValueSemanticsCopy_106_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 106;
	return Result - Input;
}
bool Run_T1_Syntax_StructValueSemanticsCopy_106_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Syntax_StructValueSemanticsCopy_106_Boundary(111, OutVal);
	return OutVal == 328 && Diff == 217;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for StructValueSemanticsCopy.
 * @topic Language
 */
class CT1_Syntax_StructValueSemanticsCopy_106_Base
{
	int32 Tag = 106;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Syntax_StructValueSemanticsCopy_106_Derived : CT1_Syntax_StructValueSemanticsCopy_106_Base
{
	int32 Eval(int32 X) const override { return CT1_Syntax_StructValueSemanticsCopy_106_Base::Eval(X) * 2; }
}
bool Run_T1_Syntax_StructValueSemanticsCopy_106_Hierarchy()
{
	CT1_Syntax_StructValueSemanticsCopy_106_Base@ Obj = CT1_Syntax_StructValueSemanticsCopy_106_Derived();
	return Obj.Eval(4) == 220;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for StructValueSemanticsCopy.
 * @topic Language
 */
int32 Run_T1_Syntax_StructValueSemanticsCopy_106_LoopAccum()
{
	int32 Acc = 106;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 113 ? Acc : -1;
}
/** @end */
