/**
 * @version v1
 * @summary Core language coverage for Access ProtectedInheritanceRead (int32 Value = 12;).
 * @topic Language
 * @topic Access
 *
 * nominal // Nominal ProtectedInheritanceRead execution path.
 * boundary // Boundary reference parameter path for ProtectedInheritanceRead.
 * hierarchy // Class hierarchy interaction for ProtectedInheritanceRead.
 * loop-accum // Control-flow loop accumulation for ProtectedInheritanceRead.
 */
/**
 * @begin nominal
 * @summary Nominal ProtectedInheritanceRead execution path.
 * @topic Language
 */
struct FT1_Access_ProtectedInheritanceRead_2_Data
{
	int32 Base = 2;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Access_ProtectedInheritanceRead_2_Nominal()
{
	FT1_Access_ProtectedInheritanceRead_2_Data D;
	int32 Sum = D.Accum(4);
	return Sum == 6 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for ProtectedInheritanceRead.
 * @topic Language
 */
int32 Helper_T1_Access_ProtectedInheritanceRead_2_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 2;
	return Result - Input;
}
bool Run_T1_Access_ProtectedInheritanceRead_2_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Access_ProtectedInheritanceRead_2_Boundary(7, OutVal);
	return OutVal == 16 && Diff == 9;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for ProtectedInheritanceRead.
 * @topic Language
 */
class CT1_Access_ProtectedInheritanceRead_2_Base
{
	int32 Tag = 2;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Access_ProtectedInheritanceRead_2_Derived : CT1_Access_ProtectedInheritanceRead_2_Base
{
	int32 Eval(int32 X) const override { return CT1_Access_ProtectedInheritanceRead_2_Base::Eval(X) * 2; }
}
bool Run_T1_Access_ProtectedInheritanceRead_2_Hierarchy()
{
	CT1_Access_ProtectedInheritanceRead_2_Base@ Obj = CT1_Access_ProtectedInheritanceRead_2_Derived();
	return Obj.Eval(4) == 12;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for ProtectedInheritanceRead.
 * @topic Language
 */
int32 Run_T1_Access_ProtectedInheritanceRead_2_LoopAccum()
{
	int32 Acc = 2;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 9 ? Acc : -1;
}
/** @end */
