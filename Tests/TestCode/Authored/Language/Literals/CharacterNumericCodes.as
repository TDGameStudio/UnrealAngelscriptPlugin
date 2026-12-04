/**
 * @version v1
 * @summary Core language coverage for Literals CharacterNumericCodes (char).
 * @topic Language
 * @topic Literals
 *
 * nominal // Nominal CharacterNumericCodes execution path.
 * boundary // Boundary reference parameter path for CharacterNumericCodes.
 * hierarchy // Class hierarchy interaction for CharacterNumericCodes.
 * loop-accum // Control-flow loop accumulation for CharacterNumericCodes.
 */
/**
 * @begin nominal
 * @summary Nominal CharacterNumericCodes execution path.
 * @topic Language
 */
struct FT1_Literals_CharacterNumericCodes_99_Data
{
	int32 Base = 99;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Literals_CharacterNumericCodes_99_Nominal()
{
	FT1_Literals_CharacterNumericCodes_99_Data D;
	int32 Sum = D.Accum(198);
	return Sum == 297 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for CharacterNumericCodes.
 * @topic Language
 */
int32 Helper_T1_Literals_CharacterNumericCodes_99_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 99;
	return Result - Input;
}
bool Run_T1_Literals_CharacterNumericCodes_99_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Literals_CharacterNumericCodes_99_Boundary(104, OutVal);
	return OutVal == 307 && Diff == 203;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for CharacterNumericCodes.
 * @topic Language
 */
class CT1_Literals_CharacterNumericCodes_99_Base
{
	int32 Tag = 99;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Literals_CharacterNumericCodes_99_Derived : CT1_Literals_CharacterNumericCodes_99_Base
{
	int32 Eval(int32 X) const override { return CT1_Literals_CharacterNumericCodes_99_Base::Eval(X) * 2; }
}
bool Run_T1_Literals_CharacterNumericCodes_99_Hierarchy()
{
	CT1_Literals_CharacterNumericCodes_99_Base@ Obj = CT1_Literals_CharacterNumericCodes_99_Derived();
	return Obj.Eval(4) == 206;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for CharacterNumericCodes.
 * @topic Language
 */
int32 Run_T1_Literals_CharacterNumericCodes_99_LoopAccum()
{
	int32 Acc = 99;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 106 ? Acc : -1;
}
/** @end */
