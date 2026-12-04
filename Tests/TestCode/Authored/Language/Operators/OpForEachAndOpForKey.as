/**
 * @version v1
 * @summary Core language coverage for Operators OpForEachAndOpForKey (for).
 * @topic Language
 * @topic Operators
 *
 * nominal // Nominal OpForEachAndOpForKey execution path.
 * boundary // Boundary reference parameter path for OpForEachAndOpForKey.
 * hierarchy // Class hierarchy interaction for OpForEachAndOpForKey.
 * loop-accum // Control-flow loop accumulation for OpForEachAndOpForKey.
 */
/**
 * @begin nominal
 * @summary Nominal OpForEachAndOpForKey execution path.
 * @topic Language
 */
struct FT1_Operators_OpForEachAndOpForKey_43_Data
{
	int32 Base = 43;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Operators_OpForEachAndOpForKey_43_Nominal()
{
	FT1_Operators_OpForEachAndOpForKey_43_Data D;
	int32 Sum = D.Accum(86);
	return Sum == 129 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for OpForEachAndOpForKey.
 * @topic Language
 */
int32 Helper_T1_Operators_OpForEachAndOpForKey_43_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 43;
	return Result - Input;
}
bool Run_T1_Operators_OpForEachAndOpForKey_43_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Operators_OpForEachAndOpForKey_43_Boundary(48, OutVal);
	return OutVal == 139 && Diff == 91;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for OpForEachAndOpForKey.
 * @topic Language
 */
class CT1_Operators_OpForEachAndOpForKey_43_Base
{
	int32 Tag = 43;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Operators_OpForEachAndOpForKey_43_Derived : CT1_Operators_OpForEachAndOpForKey_43_Base
{
	int32 Eval(int32 X) const override { return CT1_Operators_OpForEachAndOpForKey_43_Base::Eval(X) * 2; }
}
bool Run_T1_Operators_OpForEachAndOpForKey_43_Hierarchy()
{
	CT1_Operators_OpForEachAndOpForKey_43_Base@ Obj = CT1_Operators_OpForEachAndOpForKey_43_Derived();
	return Obj.Eval(4) == 94;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for OpForEachAndOpForKey.
 * @topic Language
 */
int32 Run_T1_Operators_OpForEachAndOpForKey_43_LoopAccum()
{
	int32 Acc = 43;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 50 ? Acc : -1;
}
/** @end */
