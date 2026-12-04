/**
 * @version v1
 * @summary Core language coverage for ControlFlow EarlyReturnCleanupOrder (early).
 * @topic Language
 * @topic ControlFlow
 *
 * nominal // Nominal EarlyReturnCleanupOrder execution path.
 * boundary // Boundary reference parameter path for EarlyReturnCleanupOrder.
 * hierarchy // Class hierarchy interaction for EarlyReturnCleanupOrder.
 * loop-accum // Control-flow loop accumulation for EarlyReturnCleanupOrder.
 */
/**
 * @begin nominal
 * @summary Nominal EarlyReturnCleanupOrder execution path.
 * @topic Language
 */
struct FT1_ControlFlow_EarlyReturnCleanupOrder_53_Data
{
	int32 Base = 53;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_ControlFlow_EarlyReturnCleanupOrder_53_Nominal()
{
	FT1_ControlFlow_EarlyReturnCleanupOrder_53_Data D;
	int32 Sum = D.Accum(106);
	return Sum == 159 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for EarlyReturnCleanupOrder.
 * @topic Language
 */
int32 Helper_T1_ControlFlow_EarlyReturnCleanupOrder_53_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 53;
	return Result - Input;
}
bool Run_T1_ControlFlow_EarlyReturnCleanupOrder_53_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_ControlFlow_EarlyReturnCleanupOrder_53_Boundary(58, OutVal);
	return OutVal == 169 && Diff == 111;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for EarlyReturnCleanupOrder.
 * @topic Language
 */
class CT1_ControlFlow_EarlyReturnCleanupOrder_53_Base
{
	int32 Tag = 53;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_ControlFlow_EarlyReturnCleanupOrder_53_Derived : CT1_ControlFlow_EarlyReturnCleanupOrder_53_Base
{
	int32 Eval(int32 X) const override { return CT1_ControlFlow_EarlyReturnCleanupOrder_53_Base::Eval(X) * 2; }
}
bool Run_T1_ControlFlow_EarlyReturnCleanupOrder_53_Hierarchy()
{
	CT1_ControlFlow_EarlyReturnCleanupOrder_53_Base@ Obj = CT1_ControlFlow_EarlyReturnCleanupOrder_53_Derived();
	return Obj.Eval(4) == 114;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for EarlyReturnCleanupOrder.
 * @topic Language
 */
int32 Run_T1_ControlFlow_EarlyReturnCleanupOrder_53_LoopAccum()
{
	int32 Acc = 53;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 60 ? Acc : -1;
}
/** @end */
