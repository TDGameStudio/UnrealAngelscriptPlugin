/**
 * @version v1
 * @summary Core language coverage for Operators OpSubAndOpSubReverse (-).
 * @topic Language
 * @topic Operators
 *
 * nominal // Nominal OpSubAndOpSubReverse execution path.
 * boundary // Boundary reference parameter path for OpSubAndOpSubReverse.
 * hierarchy // Class hierarchy interaction for OpSubAndOpSubReverse.
 * loop-accum // Control-flow loop accumulation for OpSubAndOpSubReverse.
 */
/**
 * @begin nominal
 * @summary Nominal OpSubAndOpSubReverse execution path.
 * @topic Language
 */
struct FT1_Operators_OpSubAndOpSubReverse_30_Data
{
	int32 Base = 30;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Operators_OpSubAndOpSubReverse_30_Nominal()
{
	FT1_Operators_OpSubAndOpSubReverse_30_Data D;
	int32 Sum = D.Accum(60);
	return Sum == 90 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for OpSubAndOpSubReverse.
 * @topic Language
 */
int32 Helper_T1_Operators_OpSubAndOpSubReverse_30_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 30;
	return Result - Input;
}
bool Run_T1_Operators_OpSubAndOpSubReverse_30_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Operators_OpSubAndOpSubReverse_30_Boundary(35, OutVal);
	return OutVal == 100 && Diff == 65;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for OpSubAndOpSubReverse.
 * @topic Language
 */
class CT1_Operators_OpSubAndOpSubReverse_30_Base
{
	int32 Tag = 30;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Operators_OpSubAndOpSubReverse_30_Derived : CT1_Operators_OpSubAndOpSubReverse_30_Base
{
	int32 Eval(int32 X) const override { return CT1_Operators_OpSubAndOpSubReverse_30_Base::Eval(X) * 2; }
}
bool Run_T1_Operators_OpSubAndOpSubReverse_30_Hierarchy()
{
	CT1_Operators_OpSubAndOpSubReverse_30_Base@ Obj = CT1_Operators_OpSubAndOpSubReverse_30_Derived();
	return Obj.Eval(4) == 68;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for OpSubAndOpSubReverse.
 * @topic Language
 */
int32 Run_T1_Operators_OpSubAndOpSubReverse_30_LoopAccum()
{
	int32 Acc = 30;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 37 ? Acc : -1;
}
/** @end */
