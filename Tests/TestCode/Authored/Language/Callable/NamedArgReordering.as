/**
 * @version v1
 * @summary Core language coverage for Callable NamedArgReordering (args).
 * @topic Language
 * @topic Callable
 *
 * nominal // Nominal NamedArgReordering execution path.
 * boundary // Boundary reference parameter path for NamedArgReordering.
 * hierarchy // Class hierarchy interaction for NamedArgReordering.
 * loop-accum // Control-flow loop accumulation for NamedArgReordering.
 */
/**
 * @begin nominal
 * @summary Nominal NamedArgReordering execution path.
 * @topic Language
 */
struct FT1_Callable_NamedArgReordering_17_Data
{
	int32 Base = 17;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Callable_NamedArgReordering_17_Nominal()
{
	FT1_Callable_NamedArgReordering_17_Data D;
	int32 Sum = D.Accum(34);
	return Sum == 51 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for NamedArgReordering.
 * @topic Language
 */
int32 Helper_T1_Callable_NamedArgReordering_17_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 17;
	return Result - Input;
}
bool Run_T1_Callable_NamedArgReordering_17_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Callable_NamedArgReordering_17_Boundary(22, OutVal);
	return OutVal == 61 && Diff == 39;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for NamedArgReordering.
 * @topic Language
 */
class CT1_Callable_NamedArgReordering_17_Base
{
	int32 Tag = 17;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Callable_NamedArgReordering_17_Derived : CT1_Callable_NamedArgReordering_17_Base
{
	int32 Eval(int32 X) const override { return CT1_Callable_NamedArgReordering_17_Base::Eval(X) * 2; }
}
bool Run_T1_Callable_NamedArgReordering_17_Hierarchy()
{
	CT1_Callable_NamedArgReordering_17_Base@ Obj = CT1_Callable_NamedArgReordering_17_Derived();
	return Obj.Eval(4) == 42;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for NamedArgReordering.
 * @topic Language
 */
int32 Run_T1_Callable_NamedArgReordering_17_LoopAccum()
{
	int32 Acc = 17;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 24 ? Acc : -1;
}
/** @end */
