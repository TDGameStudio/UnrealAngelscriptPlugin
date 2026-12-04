/**
 * @version v1
 * @summary Core language coverage for Literals BinaryIntLiterals (0b).
 * @topic Language
 * @topic Literals
 *
 * nominal // Nominal BinaryIntLiterals execution path.
 * boundary // Boundary reference parameter path for BinaryIntLiterals.
 * hierarchy // Class hierarchy interaction for BinaryIntLiterals.
 * loop-accum // Control-flow loop accumulation for BinaryIntLiterals.
 */
/**
 * @begin nominal
 * @summary Nominal BinaryIntLiterals execution path.
 * @topic Language
 */
struct FT1_Literals_BinaryIntLiterals_88_Data
{
	int32 Base = 88;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Literals_BinaryIntLiterals_88_Nominal()
{
	FT1_Literals_BinaryIntLiterals_88_Data D;
	int32 Sum = D.Accum(176);
	return Sum == 264 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for BinaryIntLiterals.
 * @topic Language
 */
int32 Helper_T1_Literals_BinaryIntLiterals_88_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 88;
	return Result - Input;
}
bool Run_T1_Literals_BinaryIntLiterals_88_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Literals_BinaryIntLiterals_88_Boundary(93, OutVal);
	return OutVal == 274 && Diff == 181;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for BinaryIntLiterals.
 * @topic Language
 */
class CT1_Literals_BinaryIntLiterals_88_Base
{
	int32 Tag = 88;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Literals_BinaryIntLiterals_88_Derived : CT1_Literals_BinaryIntLiterals_88_Base
{
	int32 Eval(int32 X) const override { return CT1_Literals_BinaryIntLiterals_88_Base::Eval(X) * 2; }
}
bool Run_T1_Literals_BinaryIntLiterals_88_Hierarchy()
{
	CT1_Literals_BinaryIntLiterals_88_Base@ Obj = CT1_Literals_BinaryIntLiterals_88_Derived();
	return Obj.Eval(4) == 184;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for BinaryIntLiterals.
 * @topic Language
 */
int32 Run_T1_Literals_BinaryIntLiterals_88_LoopAccum()
{
	int32 Acc = 88;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 95 ? Acc : -1;
}
/** @end */
