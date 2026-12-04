/**
 * @version v1
 * @summary Core language coverage for Preprocessor ConditionalClassMember (member).
 * @topic Language
 * @topic Preprocessor
 *
 * nominal // Nominal ConditionalClassMember execution path.
 * boundary // Boundary reference parameter path for ConditionalClassMember.
 * hierarchy // Class hierarchy interaction for ConditionalClassMember.
 * loop-accum // Control-flow loop accumulation for ConditionalClassMember.
 */
/**
 * @begin nominal
 * @summary Nominal ConditionalClassMember execution path.
 * @topic Language
 */
struct FT1_Preprocessor_ConditionalClassMember_81_Data
{
	int32 Base = 81;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Preprocessor_ConditionalClassMember_81_Nominal()
{
	FT1_Preprocessor_ConditionalClassMember_81_Data D;
	int32 Sum = D.Accum(162);
	return Sum == 243 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for ConditionalClassMember.
 * @topic Language
 */
int32 Helper_T1_Preprocessor_ConditionalClassMember_81_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 81;
	return Result - Input;
}
bool Run_T1_Preprocessor_ConditionalClassMember_81_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Preprocessor_ConditionalClassMember_81_Boundary(86, OutVal);
	return OutVal == 253 && Diff == 167;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for ConditionalClassMember.
 * @topic Language
 */
class CT1_Preprocessor_ConditionalClassMember_81_Base
{
	int32 Tag = 81;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Preprocessor_ConditionalClassMember_81_Derived : CT1_Preprocessor_ConditionalClassMember_81_Base
{
	int32 Eval(int32 X) const override { return CT1_Preprocessor_ConditionalClassMember_81_Base::Eval(X) * 2; }
}
bool Run_T1_Preprocessor_ConditionalClassMember_81_Hierarchy()
{
	CT1_Preprocessor_ConditionalClassMember_81_Base@ Obj = CT1_Preprocessor_ConditionalClassMember_81_Derived();
	return Obj.Eval(4) == 170;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for ConditionalClassMember.
 * @topic Language
 */
int32 Run_T1_Preprocessor_ConditionalClassMember_81_LoopAccum()
{
	int32 Acc = 81;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 88 ? Acc : -1;
}
/** @end */
