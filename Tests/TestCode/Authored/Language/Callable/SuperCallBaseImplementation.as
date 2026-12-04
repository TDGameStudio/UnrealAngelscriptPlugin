/**
 * @version v1
 * @summary Core language coverage for Callable SuperCallBaseImplementation (base).
 * @topic Language
 * @topic Callable
 *
 * nominal // Nominal SuperCallBaseImplementation execution path.
 * boundary // Boundary reference parameter path for SuperCallBaseImplementation.
 * hierarchy // Class hierarchy interaction for SuperCallBaseImplementation.
 * loop-accum // Control-flow loop accumulation for SuperCallBaseImplementation.
 */
/**
 * @begin nominal
 * @summary Nominal SuperCallBaseImplementation execution path.
 * @topic Language
 */
struct FT1_Callable_SuperCallBaseImplementation_26_Data
{
	int32 Base = 26;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Callable_SuperCallBaseImplementation_26_Nominal()
{
	FT1_Callable_SuperCallBaseImplementation_26_Data D;
	int32 Sum = D.Accum(52);
	return Sum == 78 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for SuperCallBaseImplementation.
 * @topic Language
 */
int32 Helper_T1_Callable_SuperCallBaseImplementation_26_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 26;
	return Result - Input;
}
bool Run_T1_Callable_SuperCallBaseImplementation_26_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Callable_SuperCallBaseImplementation_26_Boundary(31, OutVal);
	return OutVal == 88 && Diff == 57;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for SuperCallBaseImplementation.
 * @topic Language
 */
class CT1_Callable_SuperCallBaseImplementation_26_Base
{
	int32 Tag = 26;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Callable_SuperCallBaseImplementation_26_Derived : CT1_Callable_SuperCallBaseImplementation_26_Base
{
	int32 Eval(int32 X) const override { return CT1_Callable_SuperCallBaseImplementation_26_Base::Eval(X) * 2; }
}
bool Run_T1_Callable_SuperCallBaseImplementation_26_Hierarchy()
{
	CT1_Callable_SuperCallBaseImplementation_26_Base@ Obj = CT1_Callable_SuperCallBaseImplementation_26_Derived();
	return Obj.Eval(4) == 60;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for SuperCallBaseImplementation.
 * @topic Language
 */
int32 Run_T1_Callable_SuperCallBaseImplementation_26_LoopAccum()
{
	int32 Acc = 26;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 33 ? Acc : -1;
}
/** @end */
