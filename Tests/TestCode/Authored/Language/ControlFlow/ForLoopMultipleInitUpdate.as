/**
 * @version v1
 * @summary Core language coverage for ControlFlow ForLoopMultipleInitUpdate (multi).
 * @topic Language
 * @topic ControlFlow
 *
 * nominal // Nominal ForLoopMultipleInitUpdate execution path.
 * boundary // Boundary reference parameter path for ForLoopMultipleInitUpdate.
 * hierarchy // Class hierarchy interaction for ForLoopMultipleInitUpdate.
 * loop-accum // Control-flow loop accumulation for ForLoopMultipleInitUpdate.
 */
/**
 * @begin nominal
 * @summary Nominal ForLoopMultipleInitUpdate execution path.
 * @topic Language
 */
struct FT1_ControlFlow_ForLoopMultipleInitUpdate_50_Data
{
	int32 Base = 50;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_ControlFlow_ForLoopMultipleInitUpdate_50_Nominal()
{
	FT1_ControlFlow_ForLoopMultipleInitUpdate_50_Data D;
	int32 Sum = D.Accum(100);
	return Sum == 150 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for ForLoopMultipleInitUpdate.
 * @topic Language
 */
int32 Helper_T1_ControlFlow_ForLoopMultipleInitUpdate_50_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 50;
	return Result - Input;
}
bool Run_T1_ControlFlow_ForLoopMultipleInitUpdate_50_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_ControlFlow_ForLoopMultipleInitUpdate_50_Boundary(55, OutVal);
	return OutVal == 160 && Diff == 105;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for ForLoopMultipleInitUpdate.
 * @topic Language
 */
class CT1_ControlFlow_ForLoopMultipleInitUpdate_50_Base
{
	int32 Tag = 50;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_ControlFlow_ForLoopMultipleInitUpdate_50_Derived : CT1_ControlFlow_ForLoopMultipleInitUpdate_50_Base
{
	int32 Eval(int32 X) const override { return CT1_ControlFlow_ForLoopMultipleInitUpdate_50_Base::Eval(X) * 2; }
}
bool Run_T1_ControlFlow_ForLoopMultipleInitUpdate_50_Hierarchy()
{
	CT1_ControlFlow_ForLoopMultipleInitUpdate_50_Base@ Obj = CT1_ControlFlow_ForLoopMultipleInitUpdate_50_Derived();
	return Obj.Eval(4) == 108;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for ForLoopMultipleInitUpdate.
 * @topic Language
 */
int32 Run_T1_ControlFlow_ForLoopMultipleInitUpdate_50_LoopAccum()
{
	int32 Acc = 50;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 57 ? Acc : -1;
}
/** @end */
