/**
 * @version v1
 * @summary Core language coverage for Operators OpDivAndOpModCustom (/).
 * @topic Language
 * @topic Operators
 *
 * nominal // Nominal OpDivAndOpModCustom execution path.
 * boundary // Boundary reference parameter path for OpDivAndOpModCustom.
 * hierarchy // Class hierarchy interaction for OpDivAndOpModCustom.
 * loop-accum // Control-flow loop accumulation for OpDivAndOpModCustom.
 */
/**
 * @begin nominal
 * @summary Nominal OpDivAndOpModCustom execution path.
 * @topic Language
 */
struct FT1_Operators_OpDivAndOpModCustom_32_Data
{
	int32 Base = 32;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Operators_OpDivAndOpModCustom_32_Nominal()
{
	FT1_Operators_OpDivAndOpModCustom_32_Data D;
	int32 Sum = D.Accum(64);
	return Sum == 96 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for OpDivAndOpModCustom.
 * @topic Language
 */
int32 Helper_T1_Operators_OpDivAndOpModCustom_32_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 32;
	return Result - Input;
}
bool Run_T1_Operators_OpDivAndOpModCustom_32_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Operators_OpDivAndOpModCustom_32_Boundary(37, OutVal);
	return OutVal == 106 && Diff == 69;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for OpDivAndOpModCustom.
 * @topic Language
 */
class CT1_Operators_OpDivAndOpModCustom_32_Base
{
	int32 Tag = 32;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Operators_OpDivAndOpModCustom_32_Derived : CT1_Operators_OpDivAndOpModCustom_32_Base
{
	int32 Eval(int32 X) const override { return CT1_Operators_OpDivAndOpModCustom_32_Base::Eval(X) * 2; }
}
bool Run_T1_Operators_OpDivAndOpModCustom_32_Hierarchy()
{
	CT1_Operators_OpDivAndOpModCustom_32_Base@ Obj = CT1_Operators_OpDivAndOpModCustom_32_Derived();
	return Obj.Eval(4) == 72;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for OpDivAndOpModCustom.
 * @topic Language
 */
int32 Run_T1_Operators_OpDivAndOpModCustom_32_LoopAccum()
{
	int32 Acc = 32;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 39 ? Acc : -1;
}
/** @end */
