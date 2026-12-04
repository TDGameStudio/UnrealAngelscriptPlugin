/**
 * @version v1
 * @summary Core language coverage for Callable DefaultArgSingleAndMultiple (args).
 * @topic Language
 * @topic Callable
 *
 * nominal // Nominal DefaultArgSingleAndMultiple execution path.
 * boundary // Boundary reference parameter path for DefaultArgSingleAndMultiple.
 * hierarchy // Class hierarchy interaction for DefaultArgSingleAndMultiple.
 * loop-accum // Control-flow loop accumulation for DefaultArgSingleAndMultiple.
 */
/**
 * @begin nominal
 * @summary Nominal DefaultArgSingleAndMultiple execution path.
 * @topic Language
 */
struct FT1_Callable_DefaultArgSingleAndMultiple_16_Data
{
	int32 Base = 16;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Callable_DefaultArgSingleAndMultiple_16_Nominal()
{
	FT1_Callable_DefaultArgSingleAndMultiple_16_Data D;
	int32 Sum = D.Accum(32);
	return Sum == 48 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for DefaultArgSingleAndMultiple.
 * @topic Language
 */
int32 Helper_T1_Callable_DefaultArgSingleAndMultiple_16_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 16;
	return Result - Input;
}
bool Run_T1_Callable_DefaultArgSingleAndMultiple_16_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Callable_DefaultArgSingleAndMultiple_16_Boundary(21, OutVal);
	return OutVal == 58 && Diff == 37;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for DefaultArgSingleAndMultiple.
 * @topic Language
 */
class CT1_Callable_DefaultArgSingleAndMultiple_16_Base
{
	int32 Tag = 16;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Callable_DefaultArgSingleAndMultiple_16_Derived : CT1_Callable_DefaultArgSingleAndMultiple_16_Base
{
	int32 Eval(int32 X) const override { return CT1_Callable_DefaultArgSingleAndMultiple_16_Base::Eval(X) * 2; }
}
bool Run_T1_Callable_DefaultArgSingleAndMultiple_16_Hierarchy()
{
	CT1_Callable_DefaultArgSingleAndMultiple_16_Base@ Obj = CT1_Callable_DefaultArgSingleAndMultiple_16_Derived();
	return Obj.Eval(4) == 40;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for DefaultArgSingleAndMultiple.
 * @topic Language
 */
int32 Run_T1_Callable_DefaultArgSingleAndMultiple_16_LoopAccum()
{
	int32 Acc = 16;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 23 ? Acc : -1;
}
/** @end */
