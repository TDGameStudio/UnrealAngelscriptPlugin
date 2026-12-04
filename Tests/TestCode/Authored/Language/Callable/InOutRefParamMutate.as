/**
 * @version v1
 * @summary Core language coverage for Callable InOutRefParamMutate (param).
 * @topic Language
 * @topic Callable
 *
 * nominal // Nominal InOutRefParamMutate execution path.
 * boundary // Boundary reference parameter path for InOutRefParamMutate.
 * hierarchy // Class hierarchy interaction for InOutRefParamMutate.
 * loop-accum // Control-flow loop accumulation for InOutRefParamMutate.
 */
/**
 * @begin nominal
 * @summary Nominal InOutRefParamMutate execution path.
 * @topic Language
 */
struct FT1_Callable_InOutRefParamMutate_21_Data
{
	int32 Base = 21;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Callable_InOutRefParamMutate_21_Nominal()
{
	FT1_Callable_InOutRefParamMutate_21_Data D;
	int32 Sum = D.Accum(42);
	return Sum == 63 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for InOutRefParamMutate.
 * @topic Language
 */
int32 Helper_T1_Callable_InOutRefParamMutate_21_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 21;
	return Result - Input;
}
bool Run_T1_Callable_InOutRefParamMutate_21_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Callable_InOutRefParamMutate_21_Boundary(26, OutVal);
	return OutVal == 73 && Diff == 47;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for InOutRefParamMutate.
 * @topic Language
 */
class CT1_Callable_InOutRefParamMutate_21_Base
{
	int32 Tag = 21;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Callable_InOutRefParamMutate_21_Derived : CT1_Callable_InOutRefParamMutate_21_Base
{
	int32 Eval(int32 X) const override { return CT1_Callable_InOutRefParamMutate_21_Base::Eval(X) * 2; }
}
bool Run_T1_Callable_InOutRefParamMutate_21_Hierarchy()
{
	CT1_Callable_InOutRefParamMutate_21_Base@ Obj = CT1_Callable_InOutRefParamMutate_21_Derived();
	return Obj.Eval(4) == 50;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for InOutRefParamMutate.
 * @topic Language
 */
int32 Run_T1_Callable_InOutRefParamMutate_21_LoopAccum()
{
	int32 Acc = 21;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 28 ? Acc : -1;
}
/** @end */
