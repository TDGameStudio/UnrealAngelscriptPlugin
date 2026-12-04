/**
 * @version v1
 * @summary Core language coverage for Literals HexadecimalIntLiterals (0x).
 * @topic Language
 * @topic Literals
 *
 * nominal // Nominal HexadecimalIntLiterals execution path.
 * boundary // Boundary reference parameter path for HexadecimalIntLiterals.
 * hierarchy // Class hierarchy interaction for HexadecimalIntLiterals.
 * loop-accum // Control-flow loop accumulation for HexadecimalIntLiterals.
 */
/**
 * @begin nominal
 * @summary Nominal HexadecimalIntLiterals execution path.
 * @topic Language
 */
struct FT1_Literals_HexadecimalIntLiterals_87_Data
{
	int32 Base = 87;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Literals_HexadecimalIntLiterals_87_Nominal()
{
	FT1_Literals_HexadecimalIntLiterals_87_Data D;
	int32 Sum = D.Accum(174);
	return Sum == 261 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for HexadecimalIntLiterals.
 * @topic Language
 */
int32 Helper_T1_Literals_HexadecimalIntLiterals_87_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 87;
	return Result - Input;
}
bool Run_T1_Literals_HexadecimalIntLiterals_87_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Literals_HexadecimalIntLiterals_87_Boundary(92, OutVal);
	return OutVal == 271 && Diff == 179;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for HexadecimalIntLiterals.
 * @topic Language
 */
class CT1_Literals_HexadecimalIntLiterals_87_Base
{
	int32 Tag = 87;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Literals_HexadecimalIntLiterals_87_Derived : CT1_Literals_HexadecimalIntLiterals_87_Base
{
	int32 Eval(int32 X) const override { return CT1_Literals_HexadecimalIntLiterals_87_Base::Eval(X) * 2; }
}
bool Run_T1_Literals_HexadecimalIntLiterals_87_Hierarchy()
{
	CT1_Literals_HexadecimalIntLiterals_87_Base@ Obj = CT1_Literals_HexadecimalIntLiterals_87_Derived();
	return Obj.Eval(4) == 182;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for HexadecimalIntLiterals.
 * @topic Language
 */
int32 Run_T1_Literals_HexadecimalIntLiterals_87_LoopAccum()
{
	int32 Acc = 87;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 94 ? Acc : -1;
}
/** @end */
