/**
 * @version v1
 * @summary Core language coverage for Destructors MemberFieldReverseOrder (member).
 * @topic Language
 * @topic Destructors
 *
 * nominal // Nominal MemberFieldReverseOrder execution path.
 * boundary // Boundary reference parameter path for MemberFieldReverseOrder.
 * hierarchy // Class hierarchy interaction for MemberFieldReverseOrder.
 * loop-accum // Control-flow loop accumulation for MemberFieldReverseOrder.
 */
/**
 * @begin nominal
 * @summary Nominal MemberFieldReverseOrder execution path.
 * @topic Language
 */
struct FT1_Destructors_MemberFieldReverseOrder_67_Data
{
	int32 Base = 67;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Destructors_MemberFieldReverseOrder_67_Nominal()
{
	FT1_Destructors_MemberFieldReverseOrder_67_Data D;
	int32 Sum = D.Accum(134);
	return Sum == 201 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for MemberFieldReverseOrder.
 * @topic Language
 */
int32 Helper_T1_Destructors_MemberFieldReverseOrder_67_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 67;
	return Result - Input;
}
bool Run_T1_Destructors_MemberFieldReverseOrder_67_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Destructors_MemberFieldReverseOrder_67_Boundary(72, OutVal);
	return OutVal == 211 && Diff == 139;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for MemberFieldReverseOrder.
 * @topic Language
 */
class CT1_Destructors_MemberFieldReverseOrder_67_Base
{
	int32 Tag = 67;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Destructors_MemberFieldReverseOrder_67_Derived : CT1_Destructors_MemberFieldReverseOrder_67_Base
{
	int32 Eval(int32 X) const override { return CT1_Destructors_MemberFieldReverseOrder_67_Base::Eval(X) * 2; }
}
bool Run_T1_Destructors_MemberFieldReverseOrder_67_Hierarchy()
{
	CT1_Destructors_MemberFieldReverseOrder_67_Base@ Obj = CT1_Destructors_MemberFieldReverseOrder_67_Derived();
	return Obj.Eval(4) == 142;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for MemberFieldReverseOrder.
 * @topic Language
 */
int32 Run_T1_Destructors_MemberFieldReverseOrder_67_LoopAccum()
{
	int32 Acc = 67;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 74 ? Acc : -1;
}
/** @end */
