/**
 * @version v1
 * @summary Core language coverage for Callable InRefParamReadOnly (param).
 * @topic Language
 * @topic Callable
 *
 * nominal // Nominal InRefParamReadOnly execution path.
 * boundary // Boundary reference parameter path for InRefParamReadOnly.
 * hierarchy // Class hierarchy interaction for InRefParamReadOnly.
 * loop-accum // Control-flow loop accumulation for InRefParamReadOnly.
 */
/**
 * @begin nominal
 * @summary Nominal InRefParamReadOnly execution path.
 * @topic Language
 */
struct FT1_Callable_InRefParamReadOnly_19_Data
{
	int32 Base = 19;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Callable_InRefParamReadOnly_19_Nominal()
{
	FT1_Callable_InRefParamReadOnly_19_Data D;
	int32 Sum = D.Accum(38);
	return Sum == 57 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for InRefParamReadOnly.
 * @topic Language
 */
int32 Helper_T1_Callable_InRefParamReadOnly_19_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 19;
	return Result - Input;
}
bool Run_T1_Callable_InRefParamReadOnly_19_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Callable_InRefParamReadOnly_19_Boundary(24, OutVal);
	return OutVal == 67 && Diff == 43;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for InRefParamReadOnly.
 * @topic Language
 */
class CT1_Callable_InRefParamReadOnly_19_Base
{
	int32 Tag = 19;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Callable_InRefParamReadOnly_19_Derived : CT1_Callable_InRefParamReadOnly_19_Base
{
	int32 Eval(int32 X) const override { return CT1_Callable_InRefParamReadOnly_19_Base::Eval(X) * 2; }
}
bool Run_T1_Callable_InRefParamReadOnly_19_Hierarchy()
{
	CT1_Callable_InRefParamReadOnly_19_Base@ Obj = CT1_Callable_InRefParamReadOnly_19_Derived();
	return Obj.Eval(4) == 46;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for InRefParamReadOnly.
 * @topic Language
 */
int32 Run_T1_Callable_InRefParamReadOnly_19_LoopAccum()
{
	int32 Acc = 19;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 26 ? Acc : -1;
}
/** @end */
