/**
 * @version v1
 * @summary Core language coverage for Callable OutRefParamWriteBack (param).
 * @topic Language
 * @topic Callable
 *
 * nominal // Nominal OutRefParamWriteBack execution path.
 * boundary // Boundary reference parameter path for OutRefParamWriteBack.
 * hierarchy // Class hierarchy interaction for OutRefParamWriteBack.
 * loop-accum // Control-flow loop accumulation for OutRefParamWriteBack.
 */
/**
 * @begin nominal
 * @summary Nominal OutRefParamWriteBack execution path.
 * @topic Language
 */
struct FT1_Callable_OutRefParamWriteBack_20_Data
{
	int32 Base = 20;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Callable_OutRefParamWriteBack_20_Nominal()
{
	FT1_Callable_OutRefParamWriteBack_20_Data D;
	int32 Sum = D.Accum(40);
	return Sum == 60 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for OutRefParamWriteBack.
 * @topic Language
 */
int32 Helper_T1_Callable_OutRefParamWriteBack_20_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 20;
	return Result - Input;
}
bool Run_T1_Callable_OutRefParamWriteBack_20_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Callable_OutRefParamWriteBack_20_Boundary(25, OutVal);
	return OutVal == 70 && Diff == 45;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for OutRefParamWriteBack.
 * @topic Language
 */
class CT1_Callable_OutRefParamWriteBack_20_Base
{
	int32 Tag = 20;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Callable_OutRefParamWriteBack_20_Derived : CT1_Callable_OutRefParamWriteBack_20_Base
{
	int32 Eval(int32 X) const override { return CT1_Callable_OutRefParamWriteBack_20_Base::Eval(X) * 2; }
}
bool Run_T1_Callable_OutRefParamWriteBack_20_Hierarchy()
{
	CT1_Callable_OutRefParamWriteBack_20_Base@ Obj = CT1_Callable_OutRefParamWriteBack_20_Derived();
	return Obj.Eval(4) == 48;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for OutRefParamWriteBack.
 * @topic Language
 */
int32 Run_T1_Callable_OutRefParamWriteBack_20_LoopAccum()
{
	int32 Acc = 20;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 27 ? Acc : -1;
}
/** @end */
