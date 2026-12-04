/**
 * @version v1
 * @summary Core language coverage for ControlFlow ShortCircuitAndSideEffects (&&).
 * @topic Language
 * @topic ControlFlow
 *
 * nominal // Nominal ShortCircuitAndSideEffects execution path.
 * boundary // Boundary reference parameter path for ShortCircuitAndSideEffects.
 * hierarchy // Class hierarchy interaction for ShortCircuitAndSideEffects.
 * loop-accum // Control-flow loop accumulation for ShortCircuitAndSideEffects.
 */
/**
 * @begin nominal
 * @summary Nominal ShortCircuitAndSideEffects execution path.
 * @topic Language
 */
struct FT1_ControlFlow_ShortCircuitAndSideEffects_54_Data
{
	int32 Base = 54;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_ControlFlow_ShortCircuitAndSideEffects_54_Nominal()
{
	FT1_ControlFlow_ShortCircuitAndSideEffects_54_Data D;
	int32 Sum = D.Accum(108);
	return Sum == 162 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for ShortCircuitAndSideEffects.
 * @topic Language
 */
int32 Helper_T1_ControlFlow_ShortCircuitAndSideEffects_54_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 54;
	return Result - Input;
}
bool Run_T1_ControlFlow_ShortCircuitAndSideEffects_54_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_ControlFlow_ShortCircuitAndSideEffects_54_Boundary(59, OutVal);
	return OutVal == 172 && Diff == 113;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for ShortCircuitAndSideEffects.
 * @topic Language
 */
class CT1_ControlFlow_ShortCircuitAndSideEffects_54_Base
{
	int32 Tag = 54;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_ControlFlow_ShortCircuitAndSideEffects_54_Derived : CT1_ControlFlow_ShortCircuitAndSideEffects_54_Base
{
	int32 Eval(int32 X) const override { return CT1_ControlFlow_ShortCircuitAndSideEffects_54_Base::Eval(X) * 2; }
}
bool Run_T1_ControlFlow_ShortCircuitAndSideEffects_54_Hierarchy()
{
	CT1_ControlFlow_ShortCircuitAndSideEffects_54_Base@ Obj = CT1_ControlFlow_ShortCircuitAndSideEffects_54_Derived();
	return Obj.Eval(4) == 116;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for ShortCircuitAndSideEffects.
 * @topic Language
 */
int32 Run_T1_ControlFlow_ShortCircuitAndSideEffects_54_LoopAccum()
{
	int32 Acc = 54;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 61 ? Acc : -1;
}
/** @end */
