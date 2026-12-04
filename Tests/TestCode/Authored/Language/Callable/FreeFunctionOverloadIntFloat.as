/**
 * @version v1
 * @summary Core language coverage for Callable FreeFunctionOverloadIntFloat (overload).
 * @topic Language
 * @topic Callable
 *
 * nominal // Nominal FreeFunctionOverloadIntFloat execution path.
 * boundary // Boundary reference parameter path for FreeFunctionOverloadIntFloat.
 * hierarchy // Class hierarchy interaction for FreeFunctionOverloadIntFloat.
 * loop-accum // Control-flow loop accumulation for FreeFunctionOverloadIntFloat.
 */
/**
 * @begin nominal
 * @summary Nominal FreeFunctionOverloadIntFloat execution path.
 * @topic Language
 */
struct FT1_Callable_FreeFunctionOverloadIntFloat_15_Data
{
	int32 Base = 15;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Callable_FreeFunctionOverloadIntFloat_15_Nominal()
{
	FT1_Callable_FreeFunctionOverloadIntFloat_15_Data D;
	int32 Sum = D.Accum(30);
	return Sum == 45 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for FreeFunctionOverloadIntFloat.
 * @topic Language
 */
int32 Helper_T1_Callable_FreeFunctionOverloadIntFloat_15_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 15;
	return Result - Input;
}
bool Run_T1_Callable_FreeFunctionOverloadIntFloat_15_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Callable_FreeFunctionOverloadIntFloat_15_Boundary(20, OutVal);
	return OutVal == 55 && Diff == 35;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for FreeFunctionOverloadIntFloat.
 * @topic Language
 */
class CT1_Callable_FreeFunctionOverloadIntFloat_15_Base
{
	int32 Tag = 15;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Callable_FreeFunctionOverloadIntFloat_15_Derived : CT1_Callable_FreeFunctionOverloadIntFloat_15_Base
{
	int32 Eval(int32 X) const override { return CT1_Callable_FreeFunctionOverloadIntFloat_15_Base::Eval(X) * 2; }
}
bool Run_T1_Callable_FreeFunctionOverloadIntFloat_15_Hierarchy()
{
	CT1_Callable_FreeFunctionOverloadIntFloat_15_Base@ Obj = CT1_Callable_FreeFunctionOverloadIntFloat_15_Derived();
	return Obj.Eval(4) == 38;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for FreeFunctionOverloadIntFloat.
 * @topic Language
 */
int32 Run_T1_Callable_FreeFunctionOverloadIntFloat_15_LoopAccum()
{
	int32 Acc = 15;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 22 ? Acc : -1;
}
/** @end */
