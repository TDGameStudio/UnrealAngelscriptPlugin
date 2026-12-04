/**
 * @version v1
 * @summary Core language coverage for Literals DoublePrecisionLiterals (1e12).
 * @topic Language
 * @topic Literals
 *
 * nominal // Nominal DoublePrecisionLiterals execution path.
 * boundary // Boundary reference parameter path for DoublePrecisionLiterals.
 * hierarchy // Class hierarchy interaction for DoublePrecisionLiterals.
 * loop-accum // Control-flow loop accumulation for DoublePrecisionLiterals.
 */
/**
 * @begin nominal
 * @summary Nominal DoublePrecisionLiterals execution path.
 * @topic Language
 */
struct FT1_Literals_DoublePrecisionLiterals_91_Data
{
	int32 Base = 91;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Literals_DoublePrecisionLiterals_91_Nominal()
{
	FT1_Literals_DoublePrecisionLiterals_91_Data D;
	int32 Sum = D.Accum(182);
	return Sum == 273 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for DoublePrecisionLiterals.
 * @topic Language
 */
int32 Helper_T1_Literals_DoublePrecisionLiterals_91_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 91;
	return Result - Input;
}
bool Run_T1_Literals_DoublePrecisionLiterals_91_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Literals_DoublePrecisionLiterals_91_Boundary(96, OutVal);
	return OutVal == 283 && Diff == 187;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for DoublePrecisionLiterals.
 * @topic Language
 */
class CT1_Literals_DoublePrecisionLiterals_91_Base
{
	int32 Tag = 91;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Literals_DoublePrecisionLiterals_91_Derived : CT1_Literals_DoublePrecisionLiterals_91_Base
{
	int32 Eval(int32 X) const override { return CT1_Literals_DoublePrecisionLiterals_91_Base::Eval(X) * 2; }
}
bool Run_T1_Literals_DoublePrecisionLiterals_91_Hierarchy()
{
	CT1_Literals_DoublePrecisionLiterals_91_Base@ Obj = CT1_Literals_DoublePrecisionLiterals_91_Derived();
	return Obj.Eval(4) == 190;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for DoublePrecisionLiterals.
 * @topic Language
 */
int32 Run_T1_Literals_DoublePrecisionLiterals_91_LoopAccum()
{
	int32 Acc = 91;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 98 ? Acc : -1;
}
/** @end */
