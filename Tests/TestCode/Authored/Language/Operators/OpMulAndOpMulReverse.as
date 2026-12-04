/**
 * @version v1
 * @summary Core language coverage for Operators OpMulAndOpMulReverse (*).
 * @topic Language
 * @topic Operators
 *
 * nominal // Nominal OpMulAndOpMulReverse execution path.
 * boundary // Boundary reference parameter path for OpMulAndOpMulReverse.
 * hierarchy // Class hierarchy interaction for OpMulAndOpMulReverse.
 * loop-accum // Control-flow loop accumulation for OpMulAndOpMulReverse.
 */
/**
 * @begin nominal
 * @summary Nominal OpMulAndOpMulReverse execution path.
 * @topic Language
 */
struct FT1_Operators_OpMulAndOpMulReverse_31_Data
{
	int32 Base = 31;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Operators_OpMulAndOpMulReverse_31_Nominal()
{
	FT1_Operators_OpMulAndOpMulReverse_31_Data D;
	int32 Sum = D.Accum(62);
	return Sum == 93 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for OpMulAndOpMulReverse.
 * @topic Language
 */
int32 Helper_T1_Operators_OpMulAndOpMulReverse_31_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 31;
	return Result - Input;
}
bool Run_T1_Operators_OpMulAndOpMulReverse_31_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Operators_OpMulAndOpMulReverse_31_Boundary(36, OutVal);
	return OutVal == 103 && Diff == 67;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for OpMulAndOpMulReverse.
 * @topic Language
 */
class CT1_Operators_OpMulAndOpMulReverse_31_Base
{
	int32 Tag = 31;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Operators_OpMulAndOpMulReverse_31_Derived : CT1_Operators_OpMulAndOpMulReverse_31_Base
{
	int32 Eval(int32 X) const override { return CT1_Operators_OpMulAndOpMulReverse_31_Base::Eval(X) * 2; }
}
bool Run_T1_Operators_OpMulAndOpMulReverse_31_Hierarchy()
{
	CT1_Operators_OpMulAndOpMulReverse_31_Base@ Obj = CT1_Operators_OpMulAndOpMulReverse_31_Derived();
	return Obj.Eval(4) == 70;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for OpMulAndOpMulReverse.
 * @topic Language
 */
int32 Run_T1_Operators_OpMulAndOpMulReverse_31_LoopAccum()
{
	int32 Acc = 31;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 38 ? Acc : -1;
}
/** @end */
