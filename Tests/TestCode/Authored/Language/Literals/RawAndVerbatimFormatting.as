/**
 * @version v1
 * @summary Core language coverage for Literals RawAndVerbatimFormatting (fstr).
 * @topic Language
 * @topic Literals
 *
 * nominal // Nominal RawAndVerbatimFormatting execution path.
 * boundary // Boundary reference parameter path for RawAndVerbatimFormatting.
 * hierarchy // Class hierarchy interaction for RawAndVerbatimFormatting.
 * loop-accum // Control-flow loop accumulation for RawAndVerbatimFormatting.
 */
/**
 * @begin nominal
 * @summary Nominal RawAndVerbatimFormatting execution path.
 * @topic Language
 */
struct FT1_Literals_RawAndVerbatimFormatting_95_Data
{
	int32 Base = 95;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Literals_RawAndVerbatimFormatting_95_Nominal()
{
	FT1_Literals_RawAndVerbatimFormatting_95_Data D;
	int32 Sum = D.Accum(190);
	return Sum == 285 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for RawAndVerbatimFormatting.
 * @topic Language
 */
int32 Helper_T1_Literals_RawAndVerbatimFormatting_95_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 95;
	return Result - Input;
}
bool Run_T1_Literals_RawAndVerbatimFormatting_95_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Literals_RawAndVerbatimFormatting_95_Boundary(100, OutVal);
	return OutVal == 295 && Diff == 195;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for RawAndVerbatimFormatting.
 * @topic Language
 */
class CT1_Literals_RawAndVerbatimFormatting_95_Base
{
	int32 Tag = 95;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Literals_RawAndVerbatimFormatting_95_Derived : CT1_Literals_RawAndVerbatimFormatting_95_Base
{
	int32 Eval(int32 X) const override { return CT1_Literals_RawAndVerbatimFormatting_95_Base::Eval(X) * 2; }
}
bool Run_T1_Literals_RawAndVerbatimFormatting_95_Hierarchy()
{
	CT1_Literals_RawAndVerbatimFormatting_95_Base@ Obj = CT1_Literals_RawAndVerbatimFormatting_95_Derived();
	return Obj.Eval(4) == 198;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for RawAndVerbatimFormatting.
 * @topic Language
 */
int32 Run_T1_Literals_RawAndVerbatimFormatting_95_LoopAccum()
{
	int32 Acc = 95;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 102 ? Acc : -1;
}
/** @end */
