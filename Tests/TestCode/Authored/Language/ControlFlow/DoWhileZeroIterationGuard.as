/**
 * @version v1
 * @summary Core language coverage for ControlFlow DoWhileZeroIterationGuard (once).
 * @topic Language
 * @topic ControlFlow
 *
 * nominal // Nominal DoWhileZeroIterationGuard execution path.
 * boundary // Boundary reference parameter path for DoWhileZeroIterationGuard.
 * hierarchy // Class hierarchy interaction for DoWhileZeroIterationGuard.
 * loop-accum // Control-flow loop accumulation for DoWhileZeroIterationGuard.
 */
/**
 * @begin nominal
 * @summary Nominal DoWhileZeroIterationGuard execution path.
 * @topic Language
 */
struct FT1_ControlFlow_DoWhileZeroIterationGuard_49_Data
{
	int32 Base = 49;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_ControlFlow_DoWhileZeroIterationGuard_49_Nominal()
{
	FT1_ControlFlow_DoWhileZeroIterationGuard_49_Data D;
	int32 Sum = D.Accum(98);
	return Sum == 147 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for DoWhileZeroIterationGuard.
 * @topic Language
 */
int32 Helper_T1_ControlFlow_DoWhileZeroIterationGuard_49_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 49;
	return Result - Input;
}
bool Run_T1_ControlFlow_DoWhileZeroIterationGuard_49_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_ControlFlow_DoWhileZeroIterationGuard_49_Boundary(54, OutVal);
	return OutVal == 157 && Diff == 103;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for DoWhileZeroIterationGuard.
 * @topic Language
 */
class CT1_ControlFlow_DoWhileZeroIterationGuard_49_Base
{
	int32 Tag = 49;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_ControlFlow_DoWhileZeroIterationGuard_49_Derived : CT1_ControlFlow_DoWhileZeroIterationGuard_49_Base
{
	int32 Eval(int32 X) const override { return CT1_ControlFlow_DoWhileZeroIterationGuard_49_Base::Eval(X) * 2; }
}
bool Run_T1_ControlFlow_DoWhileZeroIterationGuard_49_Hierarchy()
{
	CT1_ControlFlow_DoWhileZeroIterationGuard_49_Base@ Obj = CT1_ControlFlow_DoWhileZeroIterationGuard_49_Derived();
	return Obj.Eval(4) == 106;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for DoWhileZeroIterationGuard.
 * @topic Language
 */
int32 Run_T1_ControlFlow_DoWhileZeroIterationGuard_49_LoopAccum()
{
	int32 Acc = 49;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 56 ? Acc : -1;
}
/** @end */
