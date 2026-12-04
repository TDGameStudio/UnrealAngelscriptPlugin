/**
 * @version v1
 * @summary Core language coverage for Access ProtectedMethodOverride (int32 Compute() const { return 21; }).
 * @topic Language
 * @topic Access
 *
 * nominal // Nominal ProtectedMethodOverride execution path.
 * boundary // Boundary reference parameter path for ProtectedMethodOverride.
 * hierarchy // Class hierarchy interaction for ProtectedMethodOverride.
 * loop-accum // Control-flow loop accumulation for ProtectedMethodOverride.
 */
/**
 * @begin nominal
 * @summary Nominal ProtectedMethodOverride execution path.
 * @topic Language
 */
struct FT1_Access_ProtectedMethodOverride_4_Data
{
	int32 Base = 4;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Access_ProtectedMethodOverride_4_Nominal()
{
	FT1_Access_ProtectedMethodOverride_4_Data D;
	int32 Sum = D.Accum(8);
	return Sum == 12 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for ProtectedMethodOverride.
 * @topic Language
 */
int32 Helper_T1_Access_ProtectedMethodOverride_4_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 4;
	return Result - Input;
}
bool Run_T1_Access_ProtectedMethodOverride_4_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Access_ProtectedMethodOverride_4_Boundary(9, OutVal);
	return OutVal == 22 && Diff == 13;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for ProtectedMethodOverride.
 * @topic Language
 */
class CT1_Access_ProtectedMethodOverride_4_Base
{
	int32 Tag = 4;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Access_ProtectedMethodOverride_4_Derived : CT1_Access_ProtectedMethodOverride_4_Base
{
	int32 Eval(int32 X) const override { return CT1_Access_ProtectedMethodOverride_4_Base::Eval(X) * 2; }
}
bool Run_T1_Access_ProtectedMethodOverride_4_Hierarchy()
{
	CT1_Access_ProtectedMethodOverride_4_Base@ Obj = CT1_Access_ProtectedMethodOverride_4_Derived();
	return Obj.Eval(4) == 16;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for ProtectedMethodOverride.
 * @topic Language
 */
int32 Run_T1_Access_ProtectedMethodOverride_4_LoopAccum()
{
	int32 Acc = 4;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 11 ? Acc : -1;
}
/** @end */
