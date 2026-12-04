/**
 * @version v1
 * @summary Core language coverage for Literals FNameLiteralSyntax (fname).
 * @topic Language
 * @topic Literals
 *
 * nominal // Nominal FNameLiteralSyntax execution path.
 * boundary // Boundary reference parameter path for FNameLiteralSyntax.
 * hierarchy // Class hierarchy interaction for FNameLiteralSyntax.
 * loop-accum // Control-flow loop accumulation for FNameLiteralSyntax.
 */
/**
 * @begin nominal
 * @summary Nominal FNameLiteralSyntax execution path.
 * @topic Language
 */
struct FT1_Literals_FNameLiteralSyntax_96_Data
{
	int32 Base = 96;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Literals_FNameLiteralSyntax_96_Nominal()
{
	FT1_Literals_FNameLiteralSyntax_96_Data D;
	int32 Sum = D.Accum(192);
	return Sum == 288 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for FNameLiteralSyntax.
 * @topic Language
 */
int32 Helper_T1_Literals_FNameLiteralSyntax_96_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 96;
	return Result - Input;
}
bool Run_T1_Literals_FNameLiteralSyntax_96_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Literals_FNameLiteralSyntax_96_Boundary(101, OutVal);
	return OutVal == 298 && Diff == 197;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for FNameLiteralSyntax.
 * @topic Language
 */
class CT1_Literals_FNameLiteralSyntax_96_Base
{
	int32 Tag = 96;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Literals_FNameLiteralSyntax_96_Derived : CT1_Literals_FNameLiteralSyntax_96_Base
{
	int32 Eval(int32 X) const override { return CT1_Literals_FNameLiteralSyntax_96_Base::Eval(X) * 2; }
}
bool Run_T1_Literals_FNameLiteralSyntax_96_Hierarchy()
{
	CT1_Literals_FNameLiteralSyntax_96_Base@ Obj = CT1_Literals_FNameLiteralSyntax_96_Derived();
	return Obj.Eval(4) == 200;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for FNameLiteralSyntax.
 * @topic Language
 */
int32 Run_T1_Literals_FNameLiteralSyntax_96_LoopAccum()
{
	int32 Acc = 96;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 103 ? Acc : -1;
}
/** @end */
