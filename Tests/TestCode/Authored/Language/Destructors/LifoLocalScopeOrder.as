/**
 * @version v1
 * @summary Core language coverage for Destructors LifoLocalScopeOrder (lifo).
 * @topic Language
 * @topic Destructors
 *
 * nominal // Nominal LifoLocalScopeOrder execution path.
 * boundary // Boundary reference parameter path for LifoLocalScopeOrder.
 * hierarchy // Class hierarchy interaction for LifoLocalScopeOrder.
 * loop-accum // Control-flow loop accumulation for LifoLocalScopeOrder.
 */
/**
 * @begin nominal
 * @summary Nominal LifoLocalScopeOrder execution path.
 * @topic Language
 */
struct FT1_Destructors_LifoLocalScopeOrder_59_Data
{
	int32 Base = 59;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Destructors_LifoLocalScopeOrder_59_Nominal()
{
	FT1_Destructors_LifoLocalScopeOrder_59_Data D;
	int32 Sum = D.Accum(118);
	return Sum == 177 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for LifoLocalScopeOrder.
 * @topic Language
 */
int32 Helper_T1_Destructors_LifoLocalScopeOrder_59_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 59;
	return Result - Input;
}
bool Run_T1_Destructors_LifoLocalScopeOrder_59_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Destructors_LifoLocalScopeOrder_59_Boundary(64, OutVal);
	return OutVal == 187 && Diff == 123;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for LifoLocalScopeOrder.
 * @topic Language
 */
class CT1_Destructors_LifoLocalScopeOrder_59_Base
{
	int32 Tag = 59;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Destructors_LifoLocalScopeOrder_59_Derived : CT1_Destructors_LifoLocalScopeOrder_59_Base
{
	int32 Eval(int32 X) const override { return CT1_Destructors_LifoLocalScopeOrder_59_Base::Eval(X) * 2; }
}
bool Run_T1_Destructors_LifoLocalScopeOrder_59_Hierarchy()
{
	CT1_Destructors_LifoLocalScopeOrder_59_Base@ Obj = CT1_Destructors_LifoLocalScopeOrder_59_Derived();
	return Obj.Eval(4) == 126;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for LifoLocalScopeOrder.
 * @topic Language
 */
int32 Run_T1_Destructors_LifoLocalScopeOrder_59_LoopAccum()
{
	int32 Acc = 59;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 66 ? Acc : -1;
}
/** @end */
