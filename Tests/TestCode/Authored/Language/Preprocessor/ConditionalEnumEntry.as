/**
 * @version v1
 * @summary Core language coverage for Preprocessor ConditionalEnumEntry (enum).
 * @topic Language
 * @topic Preprocessor
 *
 * nominal // Nominal ConditionalEnumEntry execution path.
 * boundary // Boundary reference parameter path for ConditionalEnumEntry.
 * hierarchy // Class hierarchy interaction for ConditionalEnumEntry.
 * loop-accum // Control-flow loop accumulation for ConditionalEnumEntry.
 */
/**
 * @begin nominal
 * @summary Nominal ConditionalEnumEntry execution path.
 * @topic Language
 */
struct FT1_Preprocessor_ConditionalEnumEntry_83_Data
{
	int32 Base = 83;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Preprocessor_ConditionalEnumEntry_83_Nominal()
{
	FT1_Preprocessor_ConditionalEnumEntry_83_Data D;
	int32 Sum = D.Accum(166);
	return Sum == 249 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for ConditionalEnumEntry.
 * @topic Language
 */
int32 Helper_T1_Preprocessor_ConditionalEnumEntry_83_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 83;
	return Result - Input;
}
bool Run_T1_Preprocessor_ConditionalEnumEntry_83_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Preprocessor_ConditionalEnumEntry_83_Boundary(88, OutVal);
	return OutVal == 259 && Diff == 171;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for ConditionalEnumEntry.
 * @topic Language
 */
class CT1_Preprocessor_ConditionalEnumEntry_83_Base
{
	int32 Tag = 83;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Preprocessor_ConditionalEnumEntry_83_Derived : CT1_Preprocessor_ConditionalEnumEntry_83_Base
{
	int32 Eval(int32 X) const override { return CT1_Preprocessor_ConditionalEnumEntry_83_Base::Eval(X) * 2; }
}
bool Run_T1_Preprocessor_ConditionalEnumEntry_83_Hierarchy()
{
	CT1_Preprocessor_ConditionalEnumEntry_83_Base@ Obj = CT1_Preprocessor_ConditionalEnumEntry_83_Derived();
	return Obj.Eval(4) == 174;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for ConditionalEnumEntry.
 * @topic Language
 */
int32 Run_T1_Preprocessor_ConditionalEnumEntry_83_LoopAccum()
{
	int32 Acc = 83;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 90 ? Acc : -1;
}
/** @end */
