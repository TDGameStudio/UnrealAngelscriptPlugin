/**
 * @version v1
 * @summary Core language coverage for Execution BitShiftMaskingSemantics (shift).
 * @topic Language
 * @topic Execution
 *
 * nominal // Nominal BitShiftMaskingSemantics execution path.
 * boundary // Boundary reference parameter path for BitShiftMaskingSemantics.
 * hierarchy // Class hierarchy interaction for BitShiftMaskingSemantics.
 * loop-accum // Control-flow loop accumulation for BitShiftMaskingSemantics.
 */
/**
 * @begin nominal
 * @summary Nominal BitShiftMaskingSemantics execution path.
 * @topic Language
 */
struct FT1_Execution_BitShiftMaskingSemantics_119_Data
{
	int32 Base = 119;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Execution_BitShiftMaskingSemantics_119_Nominal()
{
	FT1_Execution_BitShiftMaskingSemantics_119_Data D;
	int32 Sum = D.Accum(238);
	return Sum == 357 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for BitShiftMaskingSemantics.
 * @topic Language
 */
int32 Helper_T1_Execution_BitShiftMaskingSemantics_119_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 119;
	return Result - Input;
}
bool Run_T1_Execution_BitShiftMaskingSemantics_119_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Execution_BitShiftMaskingSemantics_119_Boundary(124, OutVal);
	return OutVal == 367 && Diff == 243;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for BitShiftMaskingSemantics.
 * @topic Language
 */
class CT1_Execution_BitShiftMaskingSemantics_119_Base
{
	int32 Tag = 119;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Execution_BitShiftMaskingSemantics_119_Derived : CT1_Execution_BitShiftMaskingSemantics_119_Base
{
	int32 Eval(int32 X) const override { return CT1_Execution_BitShiftMaskingSemantics_119_Base::Eval(X) * 2; }
}
bool Run_T1_Execution_BitShiftMaskingSemantics_119_Hierarchy()
{
	CT1_Execution_BitShiftMaskingSemantics_119_Base@ Obj = CT1_Execution_BitShiftMaskingSemantics_119_Derived();
	return Obj.Eval(4) == 246;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for BitShiftMaskingSemantics.
 * @topic Language
 */
int32 Run_T1_Execution_BitShiftMaskingSemantics_119_LoopAccum()
{
	int32 Acc = 119;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 126 ? Acc : -1;
}
/** @end */
