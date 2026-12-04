/**
 * @version v1
 * @summary Core language coverage for Execution GlobalVarInitializationOrder (global).
 * @topic Language
 * @topic Execution
 *
 * nominal // Nominal GlobalVarInitializationOrder execution path.
 * boundary // Boundary reference parameter path for GlobalVarInitializationOrder.
 * hierarchy // Class hierarchy interaction for GlobalVarInitializationOrder.
 * loop-accum // Control-flow loop accumulation for GlobalVarInitializationOrder.
 */
/**
 * @begin nominal
 * @summary Nominal GlobalVarInitializationOrder execution path.
 * @topic Language
 */
struct FT1_Execution_GlobalVarInitializationOrder_123_Data
{
	int32 Base = 123;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Execution_GlobalVarInitializationOrder_123_Nominal()
{
	FT1_Execution_GlobalVarInitializationOrder_123_Data D;
	int32 Sum = D.Accum(246);
	return Sum == 369 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for GlobalVarInitializationOrder.
 * @topic Language
 */
int32 Helper_T1_Execution_GlobalVarInitializationOrder_123_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 123;
	return Result - Input;
}
bool Run_T1_Execution_GlobalVarInitializationOrder_123_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Execution_GlobalVarInitializationOrder_123_Boundary(128, OutVal);
	return OutVal == 379 && Diff == 251;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for GlobalVarInitializationOrder.
 * @topic Language
 */
class CT1_Execution_GlobalVarInitializationOrder_123_Base
{
	int32 Tag = 123;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Execution_GlobalVarInitializationOrder_123_Derived : CT1_Execution_GlobalVarInitializationOrder_123_Base
{
	int32 Eval(int32 X) const override { return CT1_Execution_GlobalVarInitializationOrder_123_Base::Eval(X) * 2; }
}
bool Run_T1_Execution_GlobalVarInitializationOrder_123_Hierarchy()
{
	CT1_Execution_GlobalVarInitializationOrder_123_Base@ Obj = CT1_Execution_GlobalVarInitializationOrder_123_Derived();
	return Obj.Eval(4) == 254;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for GlobalVarInitializationOrder.
 * @topic Language
 */
int32 Run_T1_Execution_GlobalVarInitializationOrder_123_LoopAccum()
{
	int32 Acc = 123;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 130 ? Acc : -1;
}
/** @end */
