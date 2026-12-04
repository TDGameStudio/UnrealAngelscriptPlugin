/**
 * @version v1
 * @summary Core language coverage for Preprocessor ConditionalFunctionOverload (func).
 * @topic Language
 * @topic Preprocessor
 *
 * nominal // Nominal ConditionalFunctionOverload execution path.
 * boundary // Boundary reference parameter path for ConditionalFunctionOverload.
 * hierarchy // Class hierarchy interaction for ConditionalFunctionOverload.
 * loop-accum // Control-flow loop accumulation for ConditionalFunctionOverload.
 */
/**
 * @begin nominal
 * @summary Nominal ConditionalFunctionOverload execution path.
 * @topic Language
 */
struct FT1_Preprocessor_ConditionalFunctionOverload_82_Data
{
	int32 Base = 82;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Preprocessor_ConditionalFunctionOverload_82_Nominal()
{
	FT1_Preprocessor_ConditionalFunctionOverload_82_Data D;
	int32 Sum = D.Accum(164);
	return Sum == 246 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for ConditionalFunctionOverload.
 * @topic Language
 */
int32 Helper_T1_Preprocessor_ConditionalFunctionOverload_82_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 82;
	return Result - Input;
}
bool Run_T1_Preprocessor_ConditionalFunctionOverload_82_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Preprocessor_ConditionalFunctionOverload_82_Boundary(87, OutVal);
	return OutVal == 256 && Diff == 169;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for ConditionalFunctionOverload.
 * @topic Language
 */
class CT1_Preprocessor_ConditionalFunctionOverload_82_Base
{
	int32 Tag = 82;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Preprocessor_ConditionalFunctionOverload_82_Derived : CT1_Preprocessor_ConditionalFunctionOverload_82_Base
{
	int32 Eval(int32 X) const override { return CT1_Preprocessor_ConditionalFunctionOverload_82_Base::Eval(X) * 2; }
}
bool Run_T1_Preprocessor_ConditionalFunctionOverload_82_Hierarchy()
{
	CT1_Preprocessor_ConditionalFunctionOverload_82_Base@ Obj = CT1_Preprocessor_ConditionalFunctionOverload_82_Derived();
	return Obj.Eval(4) == 172;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for ConditionalFunctionOverload.
 * @topic Language
 */
int32 Run_T1_Preprocessor_ConditionalFunctionOverload_82_LoopAccum()
{
	int32 Acc = 82;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 89 ? Acc : -1;
}
/** @end */
