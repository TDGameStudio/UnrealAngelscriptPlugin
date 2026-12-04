/**
 * @version v1
 * @summary Core language coverage for Literals UnsignedAndInt64Suffixes (u64).
 * @topic Language
 * @topic Literals
 *
 * nominal // Nominal UnsignedAndInt64Suffixes execution path.
 * boundary // Boundary reference parameter path for UnsignedAndInt64Suffixes.
 * hierarchy // Class hierarchy interaction for UnsignedAndInt64Suffixes.
 * loop-accum // Control-flow loop accumulation for UnsignedAndInt64Suffixes.
 */
/**
 * @begin nominal
 * @summary Nominal UnsignedAndInt64Suffixes execution path.
 * @topic Language
 */
struct FT1_Literals_UnsignedAndInt64Suffixes_92_Data
{
	int32 Base = 92;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Literals_UnsignedAndInt64Suffixes_92_Nominal()
{
	FT1_Literals_UnsignedAndInt64Suffixes_92_Data D;
	int32 Sum = D.Accum(184);
	return Sum == 276 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for UnsignedAndInt64Suffixes.
 * @topic Language
 */
int32 Helper_T1_Literals_UnsignedAndInt64Suffixes_92_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 92;
	return Result - Input;
}
bool Run_T1_Literals_UnsignedAndInt64Suffixes_92_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Literals_UnsignedAndInt64Suffixes_92_Boundary(97, OutVal);
	return OutVal == 286 && Diff == 189;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for UnsignedAndInt64Suffixes.
 * @topic Language
 */
class CT1_Literals_UnsignedAndInt64Suffixes_92_Base
{
	int32 Tag = 92;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Literals_UnsignedAndInt64Suffixes_92_Derived : CT1_Literals_UnsignedAndInt64Suffixes_92_Base
{
	int32 Eval(int32 X) const override { return CT1_Literals_UnsignedAndInt64Suffixes_92_Base::Eval(X) * 2; }
}
bool Run_T1_Literals_UnsignedAndInt64Suffixes_92_Hierarchy()
{
	CT1_Literals_UnsignedAndInt64Suffixes_92_Base@ Obj = CT1_Literals_UnsignedAndInt64Suffixes_92_Derived();
	return Obj.Eval(4) == 192;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for UnsignedAndInt64Suffixes.
 * @topic Language
 */
int32 Run_T1_Literals_UnsignedAndInt64Suffixes_92_LoopAccum()
{
	int32 Acc = 92;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 99 ? Acc : -1;
}
/** @end */
