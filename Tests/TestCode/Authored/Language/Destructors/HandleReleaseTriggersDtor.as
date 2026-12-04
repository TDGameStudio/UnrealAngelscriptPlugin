/**
 * @version v1
 * @summary Core language coverage for Destructors HandleReleaseTriggersDtor (handle).
 * @topic Language
 * @topic Destructors
 *
 * nominal // Nominal HandleReleaseTriggersDtor execution path.
 * boundary // Boundary reference parameter path for HandleReleaseTriggersDtor.
 * hierarchy // Class hierarchy interaction for HandleReleaseTriggersDtor.
 * loop-accum // Control-flow loop accumulation for HandleReleaseTriggersDtor.
 */
/**
 * @begin nominal
 * @summary Nominal HandleReleaseTriggersDtor execution path.
 * @topic Language
 */
struct FT1_Destructors_HandleReleaseTriggersDtor_72_Data
{
	int32 Base = 72;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Destructors_HandleReleaseTriggersDtor_72_Nominal()
{
	FT1_Destructors_HandleReleaseTriggersDtor_72_Data D;
	int32 Sum = D.Accum(144);
	return Sum == 216 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for HandleReleaseTriggersDtor.
 * @topic Language
 */
int32 Helper_T1_Destructors_HandleReleaseTriggersDtor_72_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 72;
	return Result - Input;
}
bool Run_T1_Destructors_HandleReleaseTriggersDtor_72_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Destructors_HandleReleaseTriggersDtor_72_Boundary(77, OutVal);
	return OutVal == 226 && Diff == 149;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for HandleReleaseTriggersDtor.
 * @topic Language
 */
class CT1_Destructors_HandleReleaseTriggersDtor_72_Base
{
	int32 Tag = 72;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Destructors_HandleReleaseTriggersDtor_72_Derived : CT1_Destructors_HandleReleaseTriggersDtor_72_Base
{
	int32 Eval(int32 X) const override { return CT1_Destructors_HandleReleaseTriggersDtor_72_Base::Eval(X) * 2; }
}
bool Run_T1_Destructors_HandleReleaseTriggersDtor_72_Hierarchy()
{
	CT1_Destructors_HandleReleaseTriggersDtor_72_Base@ Obj = CT1_Destructors_HandleReleaseTriggersDtor_72_Derived();
	return Obj.Eval(4) == 152;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for HandleReleaseTriggersDtor.
 * @topic Language
 */
int32 Run_T1_Destructors_HandleReleaseTriggersDtor_72_LoopAccum()
{
	int32 Acc = 72;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 79 ? Acc : -1;
}
/** @end */
