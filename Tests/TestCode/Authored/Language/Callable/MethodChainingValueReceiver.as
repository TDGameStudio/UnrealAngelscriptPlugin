/**
 * @version v1
 * @summary Core language coverage for Callable MethodChainingValueReceiver (val).
 * @topic Language
 * @topic Callable
 *
 * nominal // Nominal MethodChainingValueReceiver execution path.
 * boundary // Boundary reference parameter path for MethodChainingValueReceiver.
 * hierarchy // Class hierarchy interaction for MethodChainingValueReceiver.
 * loop-accum // Control-flow loop accumulation for MethodChainingValueReceiver.
 */
/**
 * @begin nominal
 * @summary Nominal MethodChainingValueReceiver execution path.
 * @topic Language
 */
struct FT1_Callable_MethodChainingValueReceiver_23_Data
{
	int32 Base = 23;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Callable_MethodChainingValueReceiver_23_Nominal()
{
	FT1_Callable_MethodChainingValueReceiver_23_Data D;
	int32 Sum = D.Accum(46);
	return Sum == 69 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for MethodChainingValueReceiver.
 * @topic Language
 */
int32 Helper_T1_Callable_MethodChainingValueReceiver_23_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 23;
	return Result - Input;
}
bool Run_T1_Callable_MethodChainingValueReceiver_23_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Callable_MethodChainingValueReceiver_23_Boundary(28, OutVal);
	return OutVal == 79 && Diff == 51;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for MethodChainingValueReceiver.
 * @topic Language
 */
class CT1_Callable_MethodChainingValueReceiver_23_Base
{
	int32 Tag = 23;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Callable_MethodChainingValueReceiver_23_Derived : CT1_Callable_MethodChainingValueReceiver_23_Base
{
	int32 Eval(int32 X) const override { return CT1_Callable_MethodChainingValueReceiver_23_Base::Eval(X) * 2; }
}
bool Run_T1_Callable_MethodChainingValueReceiver_23_Hierarchy()
{
	CT1_Callable_MethodChainingValueReceiver_23_Base@ Obj = CT1_Callable_MethodChainingValueReceiver_23_Derived();
	return Obj.Eval(4) == 54;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for MethodChainingValueReceiver.
 * @topic Language
 */
int32 Run_T1_Callable_MethodChainingValueReceiver_23_LoopAccum()
{
	int32 Acc = 23;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 30 ? Acc : -1;
}
/** @end */
