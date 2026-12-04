/**
 * @version v1
 * @summary Core language coverage for Access PrivateStateWithPublicAccessor (int32 Counter = 5;).
 * @topic Language
 * @topic Access
 *
 * nominal // Nominal PrivateStateWithPublicAccessor execution path.
 * boundary // Boundary reference parameter path for PrivateStateWithPublicAccessor.
 * hierarchy // Class hierarchy interaction for PrivateStateWithPublicAccessor.
 * loop-accum // Control-flow loop accumulation for PrivateStateWithPublicAccessor.
 */
/**
 * @begin nominal
 * @summary Nominal PrivateStateWithPublicAccessor execution path.
 * @topic Language
 */
struct FT1_Access_PrivateStateWithPublicAccessor_6_Data
{
	int32 Base = 6;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Access_PrivateStateWithPublicAccessor_6_Nominal()
{
	FT1_Access_PrivateStateWithPublicAccessor_6_Data D;
	int32 Sum = D.Accum(12);
	return Sum == 18 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for PrivateStateWithPublicAccessor.
 * @topic Language
 */
int32 Helper_T1_Access_PrivateStateWithPublicAccessor_6_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 6;
	return Result - Input;
}
bool Run_T1_Access_PrivateStateWithPublicAccessor_6_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Access_PrivateStateWithPublicAccessor_6_Boundary(11, OutVal);
	return OutVal == 28 && Diff == 17;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for PrivateStateWithPublicAccessor.
 * @topic Language
 */
class CT1_Access_PrivateStateWithPublicAccessor_6_Base
{
	int32 Tag = 6;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Access_PrivateStateWithPublicAccessor_6_Derived : CT1_Access_PrivateStateWithPublicAccessor_6_Base
{
	int32 Eval(int32 X) const override { return CT1_Access_PrivateStateWithPublicAccessor_6_Base::Eval(X) * 2; }
}
bool Run_T1_Access_PrivateStateWithPublicAccessor_6_Hierarchy()
{
	CT1_Access_PrivateStateWithPublicAccessor_6_Base@ Obj = CT1_Access_PrivateStateWithPublicAccessor_6_Derived();
	return Obj.Eval(4) == 20;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for PrivateStateWithPublicAccessor.
 * @topic Language
 */
int32 Run_T1_Access_PrivateStateWithPublicAccessor_6_LoopAccum()
{
	int32 Acc = 6;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 13 ? Acc : -1;
}
/** @end */
