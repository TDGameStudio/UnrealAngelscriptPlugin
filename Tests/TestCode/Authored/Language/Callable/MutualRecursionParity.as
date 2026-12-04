/**
 * @version v1
 * @summary Core language coverage for Callable MutualRecursionParity (even).
 * @topic Language
 * @topic Callable
 *
 * nominal // Nominal MutualRecursionParity execution path.
 * boundary // Boundary reference parameter path for MutualRecursionParity.
 * hierarchy // Class hierarchy interaction for MutualRecursionParity.
 * loop-accum // Control-flow loop accumulation for MutualRecursionParity.
 */
/**
 * @begin nominal
 * @summary Nominal MutualRecursionParity execution path.
 * @topic Language
 */
struct FT1_Callable_MutualRecursionParity_28_Data
{
	int32 Base = 28;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Callable_MutualRecursionParity_28_Nominal()
{
	FT1_Callable_MutualRecursionParity_28_Data D;
	int32 Sum = D.Accum(56);
	return Sum == 84 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for MutualRecursionParity.
 * @topic Language
 */
int32 Helper_T1_Callable_MutualRecursionParity_28_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 28;
	return Result - Input;
}
bool Run_T1_Callable_MutualRecursionParity_28_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Callable_MutualRecursionParity_28_Boundary(33, OutVal);
	return OutVal == 94 && Diff == 61;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for MutualRecursionParity.
 * @topic Language
 */
class CT1_Callable_MutualRecursionParity_28_Base
{
	int32 Tag = 28;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Callable_MutualRecursionParity_28_Derived : CT1_Callable_MutualRecursionParity_28_Base
{
	int32 Eval(int32 X) const override { return CT1_Callable_MutualRecursionParity_28_Base::Eval(X) * 2; }
}
bool Run_T1_Callable_MutualRecursionParity_28_Hierarchy()
{
	CT1_Callable_MutualRecursionParity_28_Base@ Obj = CT1_Callable_MutualRecursionParity_28_Derived();
	return Obj.Eval(4) == 64;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for MutualRecursionParity.
 * @topic Language
 */
int32 Run_T1_Callable_MutualRecursionParity_28_LoopAccum()
{
	int32 Acc = 28;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 35 ? Acc : -1;
}
/** @end */
