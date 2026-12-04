/**
 * @version v1
 * @summary Core language coverage for Execution ValueStructPassByOutRef (out).
 * @topic Language
 * @topic Execution
 *
 * nominal // Nominal ValueStructPassByOutRef execution path.
 * boundary // Boundary reference parameter path for ValueStructPassByOutRef.
 * hierarchy // Class hierarchy interaction for ValueStructPassByOutRef.
 * loop-accum // Control-flow loop accumulation for ValueStructPassByOutRef.
 */
/**
 * @begin nominal
 * @summary Nominal ValueStructPassByOutRef execution path.
 * @topic Language
 */
struct FT1_Execution_ValueStructPassByOutRef_122_Data
{
	int32 Base = 122;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Execution_ValueStructPassByOutRef_122_Nominal()
{
	FT1_Execution_ValueStructPassByOutRef_122_Data D;
	int32 Sum = D.Accum(244);
	return Sum == 366 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for ValueStructPassByOutRef.
 * @topic Language
 */
int32 Helper_T1_Execution_ValueStructPassByOutRef_122_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 122;
	return Result - Input;
}
bool Run_T1_Execution_ValueStructPassByOutRef_122_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Execution_ValueStructPassByOutRef_122_Boundary(127, OutVal);
	return OutVal == 376 && Diff == 249;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for ValueStructPassByOutRef.
 * @topic Language
 */
class CT1_Execution_ValueStructPassByOutRef_122_Base
{
	int32 Tag = 122;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Execution_ValueStructPassByOutRef_122_Derived : CT1_Execution_ValueStructPassByOutRef_122_Base
{
	int32 Eval(int32 X) const override { return CT1_Execution_ValueStructPassByOutRef_122_Base::Eval(X) * 2; }
}
bool Run_T1_Execution_ValueStructPassByOutRef_122_Hierarchy()
{
	CT1_Execution_ValueStructPassByOutRef_122_Base@ Obj = CT1_Execution_ValueStructPassByOutRef_122_Derived();
	return Obj.Eval(4) == 252;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for ValueStructPassByOutRef.
 * @topic Language
 */
int32 Run_T1_Execution_ValueStructPassByOutRef_122_LoopAccum()
{
	int32 Acc = 122;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 129 ? Acc : -1;
}
/** @end */
