/**
 * @version v1
 * @summary Core language coverage for Execution DeepExpressionStackDepth (stack).
 * @topic Language
 * @topic Execution
 *
 * nominal // Nominal DeepExpressionStackDepth execution path.
 * boundary // Boundary reference parameter path for DeepExpressionStackDepth.
 * hierarchy // Class hierarchy interaction for DeepExpressionStackDepth.
 * loop-accum // Control-flow loop accumulation for DeepExpressionStackDepth.
 */
/**
 * @begin nominal
 * @summary Nominal DeepExpressionStackDepth execution path.
 * @topic Language
 */
struct FT1_Execution_DeepExpressionStackDepth_128_Data
{
	int32 Base = 128;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Execution_DeepExpressionStackDepth_128_Nominal()
{
	FT1_Execution_DeepExpressionStackDepth_128_Data D;
	int32 Sum = D.Accum(256);
	return Sum == 384 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for DeepExpressionStackDepth.
 * @topic Language
 */
int32 Helper_T1_Execution_DeepExpressionStackDepth_128_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 128;
	return Result - Input;
}
bool Run_T1_Execution_DeepExpressionStackDepth_128_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Execution_DeepExpressionStackDepth_128_Boundary(133, OutVal);
	return OutVal == 394 && Diff == 261;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for DeepExpressionStackDepth.
 * @topic Language
 */
class CT1_Execution_DeepExpressionStackDepth_128_Base
{
	int32 Tag = 128;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Execution_DeepExpressionStackDepth_128_Derived : CT1_Execution_DeepExpressionStackDepth_128_Base
{
	int32 Eval(int32 X) const override { return CT1_Execution_DeepExpressionStackDepth_128_Base::Eval(X) * 2; }
}
bool Run_T1_Execution_DeepExpressionStackDepth_128_Hierarchy()
{
	CT1_Execution_DeepExpressionStackDepth_128_Base@ Obj = CT1_Execution_DeepExpressionStackDepth_128_Derived();
	return Obj.Eval(4) == 264;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for DeepExpressionStackDepth.
 * @topic Language
 */
int32 Run_T1_Execution_DeepExpressionStackDepth_128_LoopAccum()
{
	int32 Acc = 128;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 135 ? Acc : -1;
}
/** @end */
