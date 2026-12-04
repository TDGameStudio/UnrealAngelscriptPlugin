/**
 * @version v1
 * @summary Core language coverage for Literals MultilineTripleQuoteStrings (multi).
 * @topic Language
 * @topic Literals
 *
 * nominal // Nominal MultilineTripleQuoteStrings execution path.
 * boundary // Boundary reference parameter path for MultilineTripleQuoteStrings.
 * hierarchy // Class hierarchy interaction for MultilineTripleQuoteStrings.
 * loop-accum // Control-flow loop accumulation for MultilineTripleQuoteStrings.
 */
/**
 * @begin nominal
 * @summary Nominal MultilineTripleQuoteStrings execution path.
 * @topic Language
 */
struct FT1_Literals_MultilineTripleQuoteStrings_94_Data
{
	int32 Base = 94;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Literals_MultilineTripleQuoteStrings_94_Nominal()
{
	FT1_Literals_MultilineTripleQuoteStrings_94_Data D;
	int32 Sum = D.Accum(188);
	return Sum == 282 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for MultilineTripleQuoteStrings.
 * @topic Language
 */
int32 Helper_T1_Literals_MultilineTripleQuoteStrings_94_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 94;
	return Result - Input;
}
bool Run_T1_Literals_MultilineTripleQuoteStrings_94_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Literals_MultilineTripleQuoteStrings_94_Boundary(99, OutVal);
	return OutVal == 292 && Diff == 193;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for MultilineTripleQuoteStrings.
 * @topic Language
 */
class CT1_Literals_MultilineTripleQuoteStrings_94_Base
{
	int32 Tag = 94;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Literals_MultilineTripleQuoteStrings_94_Derived : CT1_Literals_MultilineTripleQuoteStrings_94_Base
{
	int32 Eval(int32 X) const override { return CT1_Literals_MultilineTripleQuoteStrings_94_Base::Eval(X) * 2; }
}
bool Run_T1_Literals_MultilineTripleQuoteStrings_94_Hierarchy()
{
	CT1_Literals_MultilineTripleQuoteStrings_94_Base@ Obj = CT1_Literals_MultilineTripleQuoteStrings_94_Derived();
	return Obj.Eval(4) == 196;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for MultilineTripleQuoteStrings.
 * @topic Language
 */
int32 Run_T1_Literals_MultilineTripleQuoteStrings_94_LoopAccum()
{
	int32 Acc = 94;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 101 ? Acc : -1;
}
/** @end */
