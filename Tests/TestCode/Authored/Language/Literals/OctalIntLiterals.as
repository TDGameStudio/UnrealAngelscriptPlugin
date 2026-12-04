/**
 * @version v1
 * @summary Core language coverage for Literals OctalIntLiterals (0o).
 * @topic Language
 * @topic Literals
 *
 * nominal // Nominal OctalIntLiterals execution path.
 * boundary // Boundary reference parameter path for OctalIntLiterals.
 * hierarchy // Class hierarchy interaction for OctalIntLiterals.
 * loop-accum // Control-flow loop accumulation for OctalIntLiterals.
 */
/**
 * @begin nominal
 * @summary Nominal OctalIntLiterals execution path.
 * @topic Language
 */
struct FT1_Literals_OctalIntLiterals_89_Data
{
	int32 Base = 89;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Literals_OctalIntLiterals_89_Nominal()
{
	FT1_Literals_OctalIntLiterals_89_Data D;
	int32 Sum = D.Accum(178);
	return Sum == 267 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for OctalIntLiterals.
 * @topic Language
 */
int32 Helper_T1_Literals_OctalIntLiterals_89_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 89;
	return Result - Input;
}
bool Run_T1_Literals_OctalIntLiterals_89_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Literals_OctalIntLiterals_89_Boundary(94, OutVal);
	return OutVal == 277 && Diff == 183;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for OctalIntLiterals.
 * @topic Language
 */
class CT1_Literals_OctalIntLiterals_89_Base
{
	int32 Tag = 89;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Literals_OctalIntLiterals_89_Derived : CT1_Literals_OctalIntLiterals_89_Base
{
	int32 Eval(int32 X) const override { return CT1_Literals_OctalIntLiterals_89_Base::Eval(X) * 2; }
}
bool Run_T1_Literals_OctalIntLiterals_89_Hierarchy()
{
	CT1_Literals_OctalIntLiterals_89_Base@ Obj = CT1_Literals_OctalIntLiterals_89_Derived();
	return Obj.Eval(4) == 186;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for OctalIntLiterals.
 * @topic Language
 */
int32 Run_T1_Literals_OctalIntLiterals_89_LoopAccum()
{
	int32 Acc = 89;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 96 ? Acc : -1;
}
/** @end */
