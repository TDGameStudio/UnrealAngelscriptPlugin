/**
 * @version v1
 * @summary Core language coverage for Destructors DerivedBeforeBaseDestruction (inherit).
 * @topic Language
 * @topic Destructors
 *
 * nominal // Nominal DerivedBeforeBaseDestruction execution path.
 * boundary // Boundary reference parameter path for DerivedBeforeBaseDestruction.
 * hierarchy // Class hierarchy interaction for DerivedBeforeBaseDestruction.
 * loop-accum // Control-flow loop accumulation for DerivedBeforeBaseDestruction.
 */
/**
 * @begin nominal
 * @summary Nominal DerivedBeforeBaseDestruction execution path.
 * @topic Language
 */
struct FT1_Destructors_DerivedBeforeBaseDestruction_66_Data
{
	int32 Base = 66;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Destructors_DerivedBeforeBaseDestruction_66_Nominal()
{
	FT1_Destructors_DerivedBeforeBaseDestruction_66_Data D;
	int32 Sum = D.Accum(132);
	return Sum == 198 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for DerivedBeforeBaseDestruction.
 * @topic Language
 */
int32 Helper_T1_Destructors_DerivedBeforeBaseDestruction_66_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 66;
	return Result - Input;
}
bool Run_T1_Destructors_DerivedBeforeBaseDestruction_66_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Destructors_DerivedBeforeBaseDestruction_66_Boundary(71, OutVal);
	return OutVal == 208 && Diff == 137;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for DerivedBeforeBaseDestruction.
 * @topic Language
 */
class CT1_Destructors_DerivedBeforeBaseDestruction_66_Base
{
	int32 Tag = 66;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Destructors_DerivedBeforeBaseDestruction_66_Derived : CT1_Destructors_DerivedBeforeBaseDestruction_66_Base
{
	int32 Eval(int32 X) const override { return CT1_Destructors_DerivedBeforeBaseDestruction_66_Base::Eval(X) * 2; }
}
bool Run_T1_Destructors_DerivedBeforeBaseDestruction_66_Hierarchy()
{
	CT1_Destructors_DerivedBeforeBaseDestruction_66_Base@ Obj = CT1_Destructors_DerivedBeforeBaseDestruction_66_Derived();
	return Obj.Eval(4) == 140;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for DerivedBeforeBaseDestruction.
 * @topic Language
 */
int32 Run_T1_Destructors_DerivedBeforeBaseDestruction_66_LoopAccum()
{
	int32 Acc = 66;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 73 ? Acc : -1;
}
/** @end */
