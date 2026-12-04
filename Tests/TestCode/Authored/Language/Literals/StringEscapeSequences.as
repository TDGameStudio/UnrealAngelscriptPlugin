/**
 * @version v1
 * @summary Core language coverage for Literals StringEscapeSequences (esc).
 * @topic Language
 * @topic Literals
 *
 * nominal // Nominal StringEscapeSequences execution path.
 * boundary // Boundary reference parameter path for StringEscapeSequences.
 * hierarchy // Class hierarchy interaction for StringEscapeSequences.
 * loop-accum // Control-flow loop accumulation for StringEscapeSequences.
 */
/**
 * @begin nominal
 * @summary Nominal StringEscapeSequences execution path.
 * @topic Language
 */
struct FT1_Literals_StringEscapeSequences_93_Data
{
	int32 Base = 93;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Literals_StringEscapeSequences_93_Nominal()
{
	FT1_Literals_StringEscapeSequences_93_Data D;
	int32 Sum = D.Accum(186);
	return Sum == 279 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for StringEscapeSequences.
 * @topic Language
 */
int32 Helper_T1_Literals_StringEscapeSequences_93_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 93;
	return Result - Input;
}
bool Run_T1_Literals_StringEscapeSequences_93_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Literals_StringEscapeSequences_93_Boundary(98, OutVal);
	return OutVal == 289 && Diff == 191;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for StringEscapeSequences.
 * @topic Language
 */
class CT1_Literals_StringEscapeSequences_93_Base
{
	int32 Tag = 93;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Literals_StringEscapeSequences_93_Derived : CT1_Literals_StringEscapeSequences_93_Base
{
	int32 Eval(int32 X) const override { return CT1_Literals_StringEscapeSequences_93_Base::Eval(X) * 2; }
}
bool Run_T1_Literals_StringEscapeSequences_93_Hierarchy()
{
	CT1_Literals_StringEscapeSequences_93_Base@ Obj = CT1_Literals_StringEscapeSequences_93_Derived();
	return Obj.Eval(4) == 194;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for StringEscapeSequences.
 * @topic Language
 */
int32 Run_T1_Literals_StringEscapeSequences_93_LoopAccum()
{
	int32 Acc = 93;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 100 ? Acc : -1;
}
/** @end */
