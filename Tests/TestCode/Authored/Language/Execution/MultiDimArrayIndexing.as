/**
 * @version v1
 * @summary Core language coverage for Execution MultiDimArrayIndexing (multidim).
 * @topic Language
 * @topic Execution
 *
 * nominal // Nominal MultiDimArrayIndexing execution path.
 * boundary // Boundary reference parameter path for MultiDimArrayIndexing.
 * hierarchy // Class hierarchy interaction for MultiDimArrayIndexing.
 * loop-accum // Control-flow loop accumulation for MultiDimArrayIndexing.
 */
/**
 * @begin nominal
 * @summary Nominal MultiDimArrayIndexing execution path.
 * @topic Language
 */
struct FT1_Execution_MultiDimArrayIndexing_129_Data
{
	int32 Base = 129;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Execution_MultiDimArrayIndexing_129_Nominal()
{
	FT1_Execution_MultiDimArrayIndexing_129_Data D;
	int32 Sum = D.Accum(258);
	return Sum == 387 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for MultiDimArrayIndexing.
 * @topic Language
 */
int32 Helper_T1_Execution_MultiDimArrayIndexing_129_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 129;
	return Result - Input;
}
bool Run_T1_Execution_MultiDimArrayIndexing_129_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Execution_MultiDimArrayIndexing_129_Boundary(134, OutVal);
	return OutVal == 397 && Diff == 263;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for MultiDimArrayIndexing.
 * @topic Language
 */
class CT1_Execution_MultiDimArrayIndexing_129_Base
{
	int32 Tag = 129;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Execution_MultiDimArrayIndexing_129_Derived : CT1_Execution_MultiDimArrayIndexing_129_Base
{
	int32 Eval(int32 X) const override { return CT1_Execution_MultiDimArrayIndexing_129_Base::Eval(X) * 2; }
}
bool Run_T1_Execution_MultiDimArrayIndexing_129_Hierarchy()
{
	CT1_Execution_MultiDimArrayIndexing_129_Base@ Obj = CT1_Execution_MultiDimArrayIndexing_129_Derived();
	return Obj.Eval(4) == 266;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for MultiDimArrayIndexing.
 * @topic Language
 */
int32 Run_T1_Execution_MultiDimArrayIndexing_129_LoopAccum()
{
	int32 Acc = 129;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 136 ? Acc : -1;
}
/** @end */
