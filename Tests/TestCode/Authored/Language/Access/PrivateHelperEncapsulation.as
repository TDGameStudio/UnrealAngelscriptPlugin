/**
 * @version v1
 * @summary Core language coverage for Access PrivateHelperEncapsulation (int32 Value = 13;).
 * @topic Language
 * @topic Access
 *
 * nominal // Nominal PrivateHelperEncapsulation execution path.
 * boundary // Boundary reference parameter path for PrivateHelperEncapsulation.
 * hierarchy // Class hierarchy interaction for PrivateHelperEncapsulation.
 * loop-accum // Control-flow loop accumulation for PrivateHelperEncapsulation.
 */
/**
 * @begin nominal
 * @summary Nominal PrivateHelperEncapsulation execution path.
 * @topic Language
 */
struct FT1_Access_PrivateHelperEncapsulation_3_Data
{
	int32 Base = 3;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Access_PrivateHelperEncapsulation_3_Nominal()
{
	FT1_Access_PrivateHelperEncapsulation_3_Data D;
	int32 Sum = D.Accum(6);
	return Sum == 9 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for PrivateHelperEncapsulation.
 * @topic Language
 */
int32 Helper_T1_Access_PrivateHelperEncapsulation_3_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 3;
	return Result - Input;
}
bool Run_T1_Access_PrivateHelperEncapsulation_3_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Access_PrivateHelperEncapsulation_3_Boundary(8, OutVal);
	return OutVal == 19 && Diff == 11;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for PrivateHelperEncapsulation.
 * @topic Language
 */
class CT1_Access_PrivateHelperEncapsulation_3_Base
{
	int32 Tag = 3;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Access_PrivateHelperEncapsulation_3_Derived : CT1_Access_PrivateHelperEncapsulation_3_Base
{
	int32 Eval(int32 X) const override { return CT1_Access_PrivateHelperEncapsulation_3_Base::Eval(X) * 2; }
}
bool Run_T1_Access_PrivateHelperEncapsulation_3_Hierarchy()
{
	CT1_Access_PrivateHelperEncapsulation_3_Base@ Obj = CT1_Access_PrivateHelperEncapsulation_3_Derived();
	return Obj.Eval(4) == 14;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for PrivateHelperEncapsulation.
 * @topic Language
 */
int32 Run_T1_Access_PrivateHelperEncapsulation_3_LoopAccum()
{
	int32 Acc = 3;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 10 ? Acc : -1;
}
/** @end */
