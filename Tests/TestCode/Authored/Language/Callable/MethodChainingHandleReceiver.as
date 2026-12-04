/**
 * @version v1
 * @summary Core language coverage for Callable MethodChainingHandleReceiver (handle).
 * @topic Language
 * @topic Callable
 *
 * nominal // Nominal MethodChainingHandleReceiver execution path.
 * boundary // Boundary reference parameter path for MethodChainingHandleReceiver.
 * hierarchy // Class hierarchy interaction for MethodChainingHandleReceiver.
 * loop-accum // Control-flow loop accumulation for MethodChainingHandleReceiver.
 */
/**
 * @begin nominal
 * @summary Nominal MethodChainingHandleReceiver execution path.
 * @topic Language
 */
struct FT1_Callable_MethodChainingHandleReceiver_24_Data
{
	int32 Base = 24;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Callable_MethodChainingHandleReceiver_24_Nominal()
{
	FT1_Callable_MethodChainingHandleReceiver_24_Data D;
	int32 Sum = D.Accum(48);
	return Sum == 72 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for MethodChainingHandleReceiver.
 * @topic Language
 */
int32 Helper_T1_Callable_MethodChainingHandleReceiver_24_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 24;
	return Result - Input;
}
bool Run_T1_Callable_MethodChainingHandleReceiver_24_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Callable_MethodChainingHandleReceiver_24_Boundary(29, OutVal);
	return OutVal == 82 && Diff == 53;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for MethodChainingHandleReceiver.
 * @topic Language
 */
class CT1_Callable_MethodChainingHandleReceiver_24_Base
{
	int32 Tag = 24;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Callable_MethodChainingHandleReceiver_24_Derived : CT1_Callable_MethodChainingHandleReceiver_24_Base
{
	int32 Eval(int32 X) const override { return CT1_Callable_MethodChainingHandleReceiver_24_Base::Eval(X) * 2; }
}
bool Run_T1_Callable_MethodChainingHandleReceiver_24_Hierarchy()
{
	CT1_Callable_MethodChainingHandleReceiver_24_Base@ Obj = CT1_Callable_MethodChainingHandleReceiver_24_Derived();
	return Obj.Eval(4) == 56;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for MethodChainingHandleReceiver.
 * @topic Language
 */
int32 Run_T1_Callable_MethodChainingHandleReceiver_24_LoopAccum()
{
	int32 Acc = 24;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 31 ? Acc : -1;
}
/** @end */
