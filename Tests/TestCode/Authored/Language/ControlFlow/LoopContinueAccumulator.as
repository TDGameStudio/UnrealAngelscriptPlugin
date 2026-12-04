/**
 * @version v1
 * @summary Core language coverage for ControlFlow LoopContinueAccumulator (continue).
 * @topic Language
 * @topic ControlFlow
 *
 * nominal // Nominal LoopContinueAccumulator execution path.
 * boundary // Boundary reference parameter path for LoopContinueAccumulator.
 * hierarchy // Class hierarchy interaction for LoopContinueAccumulator.
 * loop-accum // Control-flow loop accumulation for LoopContinueAccumulator.
 */
/**
 * @begin nominal
 * @summary Nominal LoopContinueAccumulator execution path.
 * @topic Language
 */
struct FT1_ControlFlow_LoopContinueAccumulator_57_Data
{
	int32 Base = 57;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_ControlFlow_LoopContinueAccumulator_57_Nominal()
{
	FT1_ControlFlow_LoopContinueAccumulator_57_Data D;
	int32 Sum = D.Accum(114);
	return Sum == 171 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for LoopContinueAccumulator.
 * @topic Language
 */
int32 Helper_T1_ControlFlow_LoopContinueAccumulator_57_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 57;
	return Result - Input;
}
bool Run_T1_ControlFlow_LoopContinueAccumulator_57_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_ControlFlow_LoopContinueAccumulator_57_Boundary(62, OutVal);
	return OutVal == 181 && Diff == 119;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for LoopContinueAccumulator.
 * @topic Language
 */
class CT1_ControlFlow_LoopContinueAccumulator_57_Base
{
	int32 Tag = 57;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_ControlFlow_LoopContinueAccumulator_57_Derived : CT1_ControlFlow_LoopContinueAccumulator_57_Base
{
	int32 Eval(int32 X) const override { return CT1_ControlFlow_LoopContinueAccumulator_57_Base::Eval(X) * 2; }
}
bool Run_T1_ControlFlow_LoopContinueAccumulator_57_Hierarchy()
{
	CT1_ControlFlow_LoopContinueAccumulator_57_Base@ Obj = CT1_ControlFlow_LoopContinueAccumulator_57_Derived();
	return Obj.Eval(4) == 122;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for LoopContinueAccumulator.
 * @topic Language
 */
int32 Run_T1_ControlFlow_LoopContinueAccumulator_57_LoopAccum()
{
	int32 Acc = 57;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 64 ? Acc : -1;
}
/** @end */
