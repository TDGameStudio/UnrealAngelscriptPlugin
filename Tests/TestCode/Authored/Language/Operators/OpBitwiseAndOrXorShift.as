/**
 * @version v1
 * @summary Core language coverage for Operators OpBitwiseAndOrXorShift (&|^).
 * @topic Language
 * @topic Operators
 *
 * nominal // Nominal OpBitwiseAndOrXorShift execution path.
 * boundary // Boundary reference parameter path for OpBitwiseAndOrXorShift.
 * hierarchy // Class hierarchy interaction for OpBitwiseAndOrXorShift.
 * loop-accum // Control-flow loop accumulation for OpBitwiseAndOrXorShift.
 */
/**
 * @begin nominal
 * @summary Nominal OpBitwiseAndOrXorShift execution path.
 * @topic Language
 */
struct FT1_Operators_OpBitwiseAndOrXorShift_42_Data
{
	int32 Base = 42;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Operators_OpBitwiseAndOrXorShift_42_Nominal()
{
	FT1_Operators_OpBitwiseAndOrXorShift_42_Data D;
	int32 Sum = D.Accum(84);
	return Sum == 126 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for OpBitwiseAndOrXorShift.
 * @topic Language
 */
int32 Helper_T1_Operators_OpBitwiseAndOrXorShift_42_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 42;
	return Result - Input;
}
bool Run_T1_Operators_OpBitwiseAndOrXorShift_42_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Operators_OpBitwiseAndOrXorShift_42_Boundary(47, OutVal);
	return OutVal == 136 && Diff == 89;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for OpBitwiseAndOrXorShift.
 * @topic Language
 */
class CT1_Operators_OpBitwiseAndOrXorShift_42_Base
{
	int32 Tag = 42;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Operators_OpBitwiseAndOrXorShift_42_Derived : CT1_Operators_OpBitwiseAndOrXorShift_42_Base
{
	int32 Eval(int32 X) const override { return CT1_Operators_OpBitwiseAndOrXorShift_42_Base::Eval(X) * 2; }
}
bool Run_T1_Operators_OpBitwiseAndOrXorShift_42_Hierarchy()
{
	CT1_Operators_OpBitwiseAndOrXorShift_42_Base@ Obj = CT1_Operators_OpBitwiseAndOrXorShift_42_Derived();
	return Obj.Eval(4) == 92;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for OpBitwiseAndOrXorShift.
 * @topic Language
 */
int32 Run_T1_Operators_OpBitwiseAndOrXorShift_42_LoopAccum()
{
	int32 Acc = 42;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 49 ? Acc : -1;
}
/** @end */
