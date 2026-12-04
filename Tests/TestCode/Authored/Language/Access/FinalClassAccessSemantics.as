/**
 * @version v1
 * @summary Core language coverage for Access FinalClassAccessSemantics (int32 SealedVal = 99;).
 * @topic Language
 * @topic Access
 *
 * nominal // Nominal FinalClassAccessSemantics execution path.
 * boundary // Boundary reference parameter path for FinalClassAccessSemantics.
 * hierarchy // Class hierarchy interaction for FinalClassAccessSemantics.
 * loop-accum // Control-flow loop accumulation for FinalClassAccessSemantics.
 */
/**
 * @begin nominal
 * @summary Nominal FinalClassAccessSemantics execution path.
 * @topic Language
 */
struct FT1_Access_FinalClassAccessSemantics_9_Data
{
	int32 Base = 9;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Access_FinalClassAccessSemantics_9_Nominal()
{
	FT1_Access_FinalClassAccessSemantics_9_Data D;
	int32 Sum = D.Accum(18);
	return Sum == 27 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for FinalClassAccessSemantics.
 * @topic Language
 */
int32 Helper_T1_Access_FinalClassAccessSemantics_9_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 9;
	return Result - Input;
}
bool Run_T1_Access_FinalClassAccessSemantics_9_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Access_FinalClassAccessSemantics_9_Boundary(14, OutVal);
	return OutVal == 37 && Diff == 23;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for FinalClassAccessSemantics.
 * @topic Language
 */
class CT1_Access_FinalClassAccessSemantics_9_Base
{
	int32 Tag = 9;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Access_FinalClassAccessSemantics_9_Derived : CT1_Access_FinalClassAccessSemantics_9_Base
{
	int32 Eval(int32 X) const override { return CT1_Access_FinalClassAccessSemantics_9_Base::Eval(X) * 2; }
}
bool Run_T1_Access_FinalClassAccessSemantics_9_Hierarchy()
{
	CT1_Access_FinalClassAccessSemantics_9_Base@ Obj = CT1_Access_FinalClassAccessSemantics_9_Derived();
	return Obj.Eval(4) == 26;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for FinalClassAccessSemantics.
 * @topic Language
 */
int32 Run_T1_Access_FinalClassAccessSemantics_9_LoopAccum()
{
	int32 Acc = 9;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 16 ? Acc : -1;
}
/** @end */
