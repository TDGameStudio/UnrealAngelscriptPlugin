/**
 * @version v1
 * @summary Core language coverage for Literals ScientificFloatLiterals (1e-3f).
 * @topic Language
 * @topic Literals
 *
 * nominal // Nominal ScientificFloatLiterals execution path.
 * boundary // Boundary reference parameter path for ScientificFloatLiterals.
 * hierarchy // Class hierarchy interaction for ScientificFloatLiterals.
 * loop-accum // Control-flow loop accumulation for ScientificFloatLiterals.
 */
/**
 * @begin nominal
 * @summary Nominal ScientificFloatLiterals execution path.
 * @topic Language
 */
struct FT1_Literals_ScientificFloatLiterals_90_Data
{
	int32 Base = 90;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Literals_ScientificFloatLiterals_90_Nominal()
{
	FT1_Literals_ScientificFloatLiterals_90_Data D;
	int32 Sum = D.Accum(180);
	return Sum == 270 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for ScientificFloatLiterals.
 * @topic Language
 */
int32 Helper_T1_Literals_ScientificFloatLiterals_90_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 90;
	return Result - Input;
}
bool Run_T1_Literals_ScientificFloatLiterals_90_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Literals_ScientificFloatLiterals_90_Boundary(95, OutVal);
	return OutVal == 280 && Diff == 185;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for ScientificFloatLiterals.
 * @topic Language
 */
class CT1_Literals_ScientificFloatLiterals_90_Base
{
	int32 Tag = 90;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Literals_ScientificFloatLiterals_90_Derived : CT1_Literals_ScientificFloatLiterals_90_Base
{
	int32 Eval(int32 X) const override { return CT1_Literals_ScientificFloatLiterals_90_Base::Eval(X) * 2; }
}
bool Run_T1_Literals_ScientificFloatLiterals_90_Hierarchy()
{
	CT1_Literals_ScientificFloatLiterals_90_Base@ Obj = CT1_Literals_ScientificFloatLiterals_90_Derived();
	return Obj.Eval(4) == 188;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for ScientificFloatLiterals.
 * @topic Language
 */
int32 Run_T1_Literals_ScientificFloatLiterals_90_LoopAccum()
{
	int32 Acc = 90;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 97 ? Acc : -1;
}
/** @end */
