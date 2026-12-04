/**
 * @version v1
 * @summary Core language coverage for Callable RecursiveFactorialMemo (fact).
 * @topic Language
 * @topic Callable
 *
 * nominal // Nominal RecursiveFactorialMemo execution path.
 * boundary // Boundary reference parameter path for RecursiveFactorialMemo.
 * hierarchy // Class hierarchy interaction for RecursiveFactorialMemo.
 * loop-accum // Control-flow loop accumulation for RecursiveFactorialMemo.
 */
/**
 * @begin nominal
 * @summary Nominal RecursiveFactorialMemo execution path.
 * @topic Language
 */
struct FT1_Callable_RecursiveFactorialMemo_27_Data
{
	int32 Base = 27;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Callable_RecursiveFactorialMemo_27_Nominal()
{
	FT1_Callable_RecursiveFactorialMemo_27_Data D;
	int32 Sum = D.Accum(54);
	return Sum == 81 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for RecursiveFactorialMemo.
 * @topic Language
 */
int32 Helper_T1_Callable_RecursiveFactorialMemo_27_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 27;
	return Result - Input;
}
bool Run_T1_Callable_RecursiveFactorialMemo_27_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Callable_RecursiveFactorialMemo_27_Boundary(32, OutVal);
	return OutVal == 91 && Diff == 59;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for RecursiveFactorialMemo.
 * @topic Language
 */
class CT1_Callable_RecursiveFactorialMemo_27_Base
{
	int32 Tag = 27;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Callable_RecursiveFactorialMemo_27_Derived : CT1_Callable_RecursiveFactorialMemo_27_Base
{
	int32 Eval(int32 X) const override { return CT1_Callable_RecursiveFactorialMemo_27_Base::Eval(X) * 2; }
}
bool Run_T1_Callable_RecursiveFactorialMemo_27_Hierarchy()
{
	CT1_Callable_RecursiveFactorialMemo_27_Base@ Obj = CT1_Callable_RecursiveFactorialMemo_27_Derived();
	return Obj.Eval(4) == 62;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for RecursiveFactorialMemo.
 * @topic Language
 */
int32 Run_T1_Callable_RecursiveFactorialMemo_27_LoopAccum()
{
	int32 Acc = 27;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 34 ? Acc : -1;
}
/** @end */
