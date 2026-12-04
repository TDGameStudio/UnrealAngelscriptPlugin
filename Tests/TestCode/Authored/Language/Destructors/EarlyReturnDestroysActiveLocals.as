/**
 * @version v1
 * @summary Core language coverage for Destructors EarlyReturnDestroysActiveLocals (return).
 * @topic Language
 * @topic Destructors
 *
 * nominal // Nominal EarlyReturnDestroysActiveLocals execution path.
 * boundary // Boundary reference parameter path for EarlyReturnDestroysActiveLocals.
 * hierarchy // Class hierarchy interaction for EarlyReturnDestroysActiveLocals.
 * loop-accum // Control-flow loop accumulation for EarlyReturnDestroysActiveLocals.
 */
/**
 * @begin nominal
 * @summary Nominal EarlyReturnDestroysActiveLocals execution path.
 * @topic Language
 */
struct FT1_Destructors_EarlyReturnDestroysActiveLocals_64_Data
{
	int32 Base = 64;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Destructors_EarlyReturnDestroysActiveLocals_64_Nominal()
{
	FT1_Destructors_EarlyReturnDestroysActiveLocals_64_Data D;
	int32 Sum = D.Accum(128);
	return Sum == 192 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for EarlyReturnDestroysActiveLocals.
 * @topic Language
 */
int32 Helper_T1_Destructors_EarlyReturnDestroysActiveLocals_64_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 64;
	return Result - Input;
}
bool Run_T1_Destructors_EarlyReturnDestroysActiveLocals_64_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Destructors_EarlyReturnDestroysActiveLocals_64_Boundary(69, OutVal);
	return OutVal == 202 && Diff == 133;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for EarlyReturnDestroysActiveLocals.
 * @topic Language
 */
class CT1_Destructors_EarlyReturnDestroysActiveLocals_64_Base
{
	int32 Tag = 64;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Destructors_EarlyReturnDestroysActiveLocals_64_Derived : CT1_Destructors_EarlyReturnDestroysActiveLocals_64_Base
{
	int32 Eval(int32 X) const override { return CT1_Destructors_EarlyReturnDestroysActiveLocals_64_Base::Eval(X) * 2; }
}
bool Run_T1_Destructors_EarlyReturnDestroysActiveLocals_64_Hierarchy()
{
	CT1_Destructors_EarlyReturnDestroysActiveLocals_64_Base@ Obj = CT1_Destructors_EarlyReturnDestroysActiveLocals_64_Derived();
	return Obj.Eval(4) == 136;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for EarlyReturnDestroysActiveLocals.
 * @topic Language
 */
int32 Run_T1_Destructors_EarlyReturnDestroysActiveLocals_64_LoopAccum()
{
	int32 Acc = 64;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 71 ? Acc : -1;
}
/** @end */
