/**
 * @version v1
 * @summary Core language coverage for Execution SwitchSparseBinarySearch (sparse).
 * @topic Language
 * @topic Execution
 *
 * nominal // Nominal SwitchSparseBinarySearch execution path.
 * boundary // Boundary reference parameter path for SwitchSparseBinarySearch.
 * hierarchy // Class hierarchy interaction for SwitchSparseBinarySearch.
 * loop-accum // Control-flow loop accumulation for SwitchSparseBinarySearch.
 */
/**
 * @begin nominal
 * @summary Nominal SwitchSparseBinarySearch execution path.
 * @topic Language
 */
struct FT1_Execution_SwitchSparseBinarySearch_127_Data
{
	int32 Base = 127;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Execution_SwitchSparseBinarySearch_127_Nominal()
{
	FT1_Execution_SwitchSparseBinarySearch_127_Data D;
	int32 Sum = D.Accum(254);
	return Sum == 381 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for SwitchSparseBinarySearch.
 * @topic Language
 */
int32 Helper_T1_Execution_SwitchSparseBinarySearch_127_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 127;
	return Result - Input;
}
bool Run_T1_Execution_SwitchSparseBinarySearch_127_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Execution_SwitchSparseBinarySearch_127_Boundary(132, OutVal);
	return OutVal == 391 && Diff == 259;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for SwitchSparseBinarySearch.
 * @topic Language
 */
class CT1_Execution_SwitchSparseBinarySearch_127_Base
{
	int32 Tag = 127;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Execution_SwitchSparseBinarySearch_127_Derived : CT1_Execution_SwitchSparseBinarySearch_127_Base
{
	int32 Eval(int32 X) const override { return CT1_Execution_SwitchSparseBinarySearch_127_Base::Eval(X) * 2; }
}
bool Run_T1_Execution_SwitchSparseBinarySearch_127_Hierarchy()
{
	CT1_Execution_SwitchSparseBinarySearch_127_Base@ Obj = CT1_Execution_SwitchSparseBinarySearch_127_Derived();
	return Obj.Eval(4) == 262;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for SwitchSparseBinarySearch.
 * @topic Language
 */
int32 Run_T1_Execution_SwitchSparseBinarySearch_127_LoopAccum()
{
	int32 Acc = 127;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 134 ? Acc : -1;
}
/** @end */
