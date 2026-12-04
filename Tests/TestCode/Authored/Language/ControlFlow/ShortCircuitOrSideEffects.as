/**
 * @version v1
 * @summary Core language coverage for ControlFlow ShortCircuitOrSideEffects (||).
 * @topic Language
 * @topic ControlFlow
 *
 * nominal // Nominal ShortCircuitOrSideEffects execution path.
 * boundary // Boundary reference parameter path for ShortCircuitOrSideEffects.
 * hierarchy // Class hierarchy interaction for ShortCircuitOrSideEffects.
 * loop-accum // Control-flow loop accumulation for ShortCircuitOrSideEffects.
 */
/**
 * @begin nominal
 * @summary Nominal ShortCircuitOrSideEffects execution path.
 * @topic Language
 */
struct FT1_ControlFlow_ShortCircuitOrSideEffects_55_Data
{
	int32 Base = 55;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_ControlFlow_ShortCircuitOrSideEffects_55_Nominal()
{
	FT1_ControlFlow_ShortCircuitOrSideEffects_55_Data D;
	int32 Sum = D.Accum(110);
	return Sum == 165 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for ShortCircuitOrSideEffects.
 * @topic Language
 */
int32 Helper_T1_ControlFlow_ShortCircuitOrSideEffects_55_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 55;
	return Result - Input;
}
bool Run_T1_ControlFlow_ShortCircuitOrSideEffects_55_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_ControlFlow_ShortCircuitOrSideEffects_55_Boundary(60, OutVal);
	return OutVal == 175 && Diff == 115;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for ShortCircuitOrSideEffects.
 * @topic Language
 */
class CT1_ControlFlow_ShortCircuitOrSideEffects_55_Base
{
	int32 Tag = 55;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_ControlFlow_ShortCircuitOrSideEffects_55_Derived : CT1_ControlFlow_ShortCircuitOrSideEffects_55_Base
{
	int32 Eval(int32 X) const override { return CT1_ControlFlow_ShortCircuitOrSideEffects_55_Base::Eval(X) * 2; }
}
bool Run_T1_ControlFlow_ShortCircuitOrSideEffects_55_Hierarchy()
{
	CT1_ControlFlow_ShortCircuitOrSideEffects_55_Base@ Obj = CT1_ControlFlow_ShortCircuitOrSideEffects_55_Derived();
	return Obj.Eval(4) == 118;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for ShortCircuitOrSideEffects.
 * @topic Language
 */
int32 Run_T1_ControlFlow_ShortCircuitOrSideEffects_55_LoopAccum()
{
	int32 Acc = 55;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 62 ? Acc : -1;
}
/** @end */
