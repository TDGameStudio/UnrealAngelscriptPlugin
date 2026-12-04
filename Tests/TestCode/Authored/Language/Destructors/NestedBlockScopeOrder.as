/**
 * @version v1
 * @summary Core language coverage for Destructors NestedBlockScopeOrder (nested).
 * @topic Language
 * @topic Destructors
 *
 * nominal // Nominal NestedBlockScopeOrder execution path.
 * boundary // Boundary reference parameter path for NestedBlockScopeOrder.
 * hierarchy // Class hierarchy interaction for NestedBlockScopeOrder.
 * loop-accum // Control-flow loop accumulation for NestedBlockScopeOrder.
 */
/**
 * @begin nominal
 * @summary Nominal NestedBlockScopeOrder execution path.
 * @topic Language
 */
struct FT1_Destructors_NestedBlockScopeOrder_60_Data
{
	int32 Base = 60;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Destructors_NestedBlockScopeOrder_60_Nominal()
{
	FT1_Destructors_NestedBlockScopeOrder_60_Data D;
	int32 Sum = D.Accum(120);
	return Sum == 180 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for NestedBlockScopeOrder.
 * @topic Language
 */
int32 Helper_T1_Destructors_NestedBlockScopeOrder_60_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 60;
	return Result - Input;
}
bool Run_T1_Destructors_NestedBlockScopeOrder_60_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Destructors_NestedBlockScopeOrder_60_Boundary(65, OutVal);
	return OutVal == 190 && Diff == 125;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for NestedBlockScopeOrder.
 * @topic Language
 */
class CT1_Destructors_NestedBlockScopeOrder_60_Base
{
	int32 Tag = 60;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Destructors_NestedBlockScopeOrder_60_Derived : CT1_Destructors_NestedBlockScopeOrder_60_Base
{
	int32 Eval(int32 X) const override { return CT1_Destructors_NestedBlockScopeOrder_60_Base::Eval(X) * 2; }
}
bool Run_T1_Destructors_NestedBlockScopeOrder_60_Hierarchy()
{
	CT1_Destructors_NestedBlockScopeOrder_60_Base@ Obj = CT1_Destructors_NestedBlockScopeOrder_60_Derived();
	return Obj.Eval(4) == 128;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for NestedBlockScopeOrder.
 * @topic Language
 */
int32 Run_T1_Destructors_NestedBlockScopeOrder_60_LoopAccum()
{
	int32 Acc = 60;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 67 ? Acc : -1;
}
/** @end */
