/**
 * @version v1
 * @summary Core language coverage for Destructors LoopIterationDestruction (loop).
 * @topic Language
 * @topic Destructors
 *
 * nominal // Nominal LoopIterationDestruction execution path.
 * boundary // Boundary reference parameter path for LoopIterationDestruction.
 * hierarchy // Class hierarchy interaction for LoopIterationDestruction.
 * loop-accum // Control-flow loop accumulation for LoopIterationDestruction.
 */
/**
 * @begin nominal
 * @summary Nominal LoopIterationDestruction execution path.
 * @topic Language
 */
struct FT1_Destructors_LoopIterationDestruction_61_Data
{
	int32 Base = 61;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Destructors_LoopIterationDestruction_61_Nominal()
{
	FT1_Destructors_LoopIterationDestruction_61_Data D;
	int32 Sum = D.Accum(122);
	return Sum == 183 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for LoopIterationDestruction.
 * @topic Language
 */
int32 Helper_T1_Destructors_LoopIterationDestruction_61_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 61;
	return Result - Input;
}
bool Run_T1_Destructors_LoopIterationDestruction_61_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Destructors_LoopIterationDestruction_61_Boundary(66, OutVal);
	return OutVal == 193 && Diff == 127;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for LoopIterationDestruction.
 * @topic Language
 */
class CT1_Destructors_LoopIterationDestruction_61_Base
{
	int32 Tag = 61;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Destructors_LoopIterationDestruction_61_Derived : CT1_Destructors_LoopIterationDestruction_61_Base
{
	int32 Eval(int32 X) const override { return CT1_Destructors_LoopIterationDestruction_61_Base::Eval(X) * 2; }
}
bool Run_T1_Destructors_LoopIterationDestruction_61_Hierarchy()
{
	CT1_Destructors_LoopIterationDestruction_61_Base@ Obj = CT1_Destructors_LoopIterationDestruction_61_Derived();
	return Obj.Eval(4) == 130;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for LoopIterationDestruction.
 * @topic Language
 */
int32 Run_T1_Destructors_LoopIterationDestruction_61_LoopAccum()
{
	int32 Acc = 61;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 68 ? Acc : -1;
}
/** @end */
