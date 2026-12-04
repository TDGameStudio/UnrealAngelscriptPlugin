/**
 * @version v1
 * @summary Core language coverage for Callable ConstRefReturnValue (ret).
 * @topic Language
 * @topic Callable
 *
 * nominal // Nominal ConstRefReturnValue execution path.
 * boundary // Boundary reference parameter path for ConstRefReturnValue.
 * hierarchy // Class hierarchy interaction for ConstRefReturnValue.
 * loop-accum // Control-flow loop accumulation for ConstRefReturnValue.
 */
/**
 * @begin nominal
 * @summary Nominal ConstRefReturnValue execution path.
 * @topic Language
 */
struct FT1_Callable_ConstRefReturnValue_22_Data
{
	int32 Base = 22;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Callable_ConstRefReturnValue_22_Nominal()
{
	FT1_Callable_ConstRefReturnValue_22_Data D;
	int32 Sum = D.Accum(44);
	return Sum == 66 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for ConstRefReturnValue.
 * @topic Language
 */
int32 Helper_T1_Callable_ConstRefReturnValue_22_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 22;
	return Result - Input;
}
bool Run_T1_Callable_ConstRefReturnValue_22_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Callable_ConstRefReturnValue_22_Boundary(27, OutVal);
	return OutVal == 76 && Diff == 49;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for ConstRefReturnValue.
 * @topic Language
 */
class CT1_Callable_ConstRefReturnValue_22_Base
{
	int32 Tag = 22;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Callable_ConstRefReturnValue_22_Derived : CT1_Callable_ConstRefReturnValue_22_Base
{
	int32 Eval(int32 X) const override { return CT1_Callable_ConstRefReturnValue_22_Base::Eval(X) * 2; }
}
bool Run_T1_Callable_ConstRefReturnValue_22_Hierarchy()
{
	CT1_Callable_ConstRefReturnValue_22_Base@ Obj = CT1_Callable_ConstRefReturnValue_22_Derived();
	return Obj.Eval(4) == 52;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for ConstRefReturnValue.
 * @topic Language
 */
int32 Run_T1_Callable_ConstRefReturnValue_22_LoopAccum()
{
	int32 Acc = 22;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 29 ? Acc : -1;
}
/** @end */
