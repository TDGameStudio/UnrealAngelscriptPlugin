/**
 * @version v1
 * @summary Core language coverage for Callable VirtualMethodDynamicDispatch (dyn).
 * @topic Language
 * @topic Callable
 *
 * nominal // Nominal VirtualMethodDynamicDispatch execution path.
 * boundary // Boundary reference parameter path for VirtualMethodDynamicDispatch.
 * hierarchy // Class hierarchy interaction for VirtualMethodDynamicDispatch.
 * loop-accum // Control-flow loop accumulation for VirtualMethodDynamicDispatch.
 */
/**
 * @begin nominal
 * @summary Nominal VirtualMethodDynamicDispatch execution path.
 * @topic Language
 */
struct FT1_Callable_VirtualMethodDynamicDispatch_25_Data
{
	int32 Base = 25;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Callable_VirtualMethodDynamicDispatch_25_Nominal()
{
	FT1_Callable_VirtualMethodDynamicDispatch_25_Data D;
	int32 Sum = D.Accum(50);
	return Sum == 75 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for VirtualMethodDynamicDispatch.
 * @topic Language
 */
int32 Helper_T1_Callable_VirtualMethodDynamicDispatch_25_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 25;
	return Result - Input;
}
bool Run_T1_Callable_VirtualMethodDynamicDispatch_25_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Callable_VirtualMethodDynamicDispatch_25_Boundary(30, OutVal);
	return OutVal == 85 && Diff == 55;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for VirtualMethodDynamicDispatch.
 * @topic Language
 */
class CT1_Callable_VirtualMethodDynamicDispatch_25_Base
{
	int32 Tag = 25;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Callable_VirtualMethodDynamicDispatch_25_Derived : CT1_Callable_VirtualMethodDynamicDispatch_25_Base
{
	int32 Eval(int32 X) const override { return CT1_Callable_VirtualMethodDynamicDispatch_25_Base::Eval(X) * 2; }
}
bool Run_T1_Callable_VirtualMethodDynamicDispatch_25_Hierarchy()
{
	CT1_Callable_VirtualMethodDynamicDispatch_25_Base@ Obj = CT1_Callable_VirtualMethodDynamicDispatch_25_Derived();
	return Obj.Eval(4) == 58;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for VirtualMethodDynamicDispatch.
 * @topic Language
 */
int32 Run_T1_Callable_VirtualMethodDynamicDispatch_25_LoopAccum()
{
	int32 Acc = 25;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 32 ? Acc : -1;
}
/** @end */
