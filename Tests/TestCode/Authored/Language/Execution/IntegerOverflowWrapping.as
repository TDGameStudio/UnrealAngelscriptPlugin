/**
 * @version v1
 * @summary Core language coverage for Execution IntegerOverflowWrapping (wrap).
 * @topic Language
 * @topic Execution
 *
 * nominal // Nominal IntegerOverflowWrapping execution path.
 * boundary // Boundary reference parameter path for IntegerOverflowWrapping.
 * hierarchy // Class hierarchy interaction for IntegerOverflowWrapping.
 * loop-accum // Control-flow loop accumulation for IntegerOverflowWrapping.
 */
/**
 * @begin nominal
 * @summary Nominal IntegerOverflowWrapping execution path.
 * @topic Language
 */
struct FT1_Execution_IntegerOverflowWrapping_116_Data
{
	int32 Base = 116;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Execution_IntegerOverflowWrapping_116_Nominal()
{
	FT1_Execution_IntegerOverflowWrapping_116_Data D;
	int32 Sum = D.Accum(232);
	return Sum == 348 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for IntegerOverflowWrapping.
 * @topic Language
 */
int32 Helper_T1_Execution_IntegerOverflowWrapping_116_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 116;
	return Result - Input;
}
bool Run_T1_Execution_IntegerOverflowWrapping_116_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Execution_IntegerOverflowWrapping_116_Boundary(121, OutVal);
	return OutVal == 358 && Diff == 237;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for IntegerOverflowWrapping.
 * @topic Language
 */
class CT1_Execution_IntegerOverflowWrapping_116_Base
{
	int32 Tag = 116;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Execution_IntegerOverflowWrapping_116_Derived : CT1_Execution_IntegerOverflowWrapping_116_Base
{
	int32 Eval(int32 X) const override { return CT1_Execution_IntegerOverflowWrapping_116_Base::Eval(X) * 2; }
}
bool Run_T1_Execution_IntegerOverflowWrapping_116_Hierarchy()
{
	CT1_Execution_IntegerOverflowWrapping_116_Base@ Obj = CT1_Execution_IntegerOverflowWrapping_116_Derived();
	return Obj.Eval(4) == 240;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for IntegerOverflowWrapping.
 * @topic Language
 */
int32 Run_T1_Execution_IntegerOverflowWrapping_116_LoopAccum()
{
	int32 Acc = 116;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 123 ? Acc : -1;
}
/** @end */
