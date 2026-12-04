/**
 * @version v1
 * @summary Core language coverage for Destructors ShortCircuitSkippedBranchNoDtor (short).
 * @topic Language
 * @topic Destructors
 *
 * nominal // Nominal ShortCircuitSkippedBranchNoDtor execution path.
 * boundary // Boundary reference parameter path for ShortCircuitSkippedBranchNoDtor.
 * hierarchy // Class hierarchy interaction for ShortCircuitSkippedBranchNoDtor.
 * loop-accum // Control-flow loop accumulation for ShortCircuitSkippedBranchNoDtor.
 */
/**
 * @begin nominal
 * @summary Nominal ShortCircuitSkippedBranchNoDtor execution path.
 * @topic Language
 */
struct FT1_Destructors_ShortCircuitSkippedBranchNoDtor_70_Data
{
	int32 Base = 70;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Destructors_ShortCircuitSkippedBranchNoDtor_70_Nominal()
{
	FT1_Destructors_ShortCircuitSkippedBranchNoDtor_70_Data D;
	int32 Sum = D.Accum(140);
	return Sum == 210 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for ShortCircuitSkippedBranchNoDtor.
 * @topic Language
 */
int32 Helper_T1_Destructors_ShortCircuitSkippedBranchNoDtor_70_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 70;
	return Result - Input;
}
bool Run_T1_Destructors_ShortCircuitSkippedBranchNoDtor_70_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Destructors_ShortCircuitSkippedBranchNoDtor_70_Boundary(75, OutVal);
	return OutVal == 220 && Diff == 145;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for ShortCircuitSkippedBranchNoDtor.
 * @topic Language
 */
class CT1_Destructors_ShortCircuitSkippedBranchNoDtor_70_Base
{
	int32 Tag = 70;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Destructors_ShortCircuitSkippedBranchNoDtor_70_Derived : CT1_Destructors_ShortCircuitSkippedBranchNoDtor_70_Base
{
	int32 Eval(int32 X) const override { return CT1_Destructors_ShortCircuitSkippedBranchNoDtor_70_Base::Eval(X) * 2; }
}
bool Run_T1_Destructors_ShortCircuitSkippedBranchNoDtor_70_Hierarchy()
{
	CT1_Destructors_ShortCircuitSkippedBranchNoDtor_70_Base@ Obj = CT1_Destructors_ShortCircuitSkippedBranchNoDtor_70_Derived();
	return Obj.Eval(4) == 148;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for ShortCircuitSkippedBranchNoDtor.
 * @topic Language
 */
int32 Run_T1_Destructors_ShortCircuitSkippedBranchNoDtor_70_LoopAccum()
{
	int32 Acc = 70;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 77 ? Acc : -1;
}
/** @end */
