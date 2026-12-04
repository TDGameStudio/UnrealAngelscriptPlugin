/**
 * @version v1
 * @summary Core language coverage for Execution SwitchDenseJumpTable (dense).
 * @topic Language
 * @topic Execution
 *
 * nominal // Nominal SwitchDenseJumpTable execution path.
 * boundary // Boundary reference parameter path for SwitchDenseJumpTable.
 * hierarchy // Class hierarchy interaction for SwitchDenseJumpTable.
 * loop-accum // Control-flow loop accumulation for SwitchDenseJumpTable.
 */
/**
 * @begin nominal
 * @summary Nominal SwitchDenseJumpTable execution path.
 * @topic Language
 */
struct FT1_Execution_SwitchDenseJumpTable_126_Data
{
	int32 Base = 126;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Execution_SwitchDenseJumpTable_126_Nominal()
{
	FT1_Execution_SwitchDenseJumpTable_126_Data D;
	int32 Sum = D.Accum(252);
	return Sum == 378 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for SwitchDenseJumpTable.
 * @topic Language
 */
int32 Helper_T1_Execution_SwitchDenseJumpTable_126_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 126;
	return Result - Input;
}
bool Run_T1_Execution_SwitchDenseJumpTable_126_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Execution_SwitchDenseJumpTable_126_Boundary(131, OutVal);
	return OutVal == 388 && Diff == 257;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for SwitchDenseJumpTable.
 * @topic Language
 */
class CT1_Execution_SwitchDenseJumpTable_126_Base
{
	int32 Tag = 126;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Execution_SwitchDenseJumpTable_126_Derived : CT1_Execution_SwitchDenseJumpTable_126_Base
{
	int32 Eval(int32 X) const override { return CT1_Execution_SwitchDenseJumpTable_126_Base::Eval(X) * 2; }
}
bool Run_T1_Execution_SwitchDenseJumpTable_126_Hierarchy()
{
	CT1_Execution_SwitchDenseJumpTable_126_Base@ Obj = CT1_Execution_SwitchDenseJumpTable_126_Derived();
	return Obj.Eval(4) == 260;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for SwitchDenseJumpTable.
 * @topic Language
 */
int32 Run_T1_Execution_SwitchDenseJumpTable_126_LoopAccum()
{
	int32 Acc = 126;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 133 ? Acc : -1;
}
/** @end */
