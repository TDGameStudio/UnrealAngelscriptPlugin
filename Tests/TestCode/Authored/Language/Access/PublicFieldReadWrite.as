/**
 * @version v1
 * @summary Core language coverage for Access PublicFieldReadWrite (int32 Value = 11;).
 * @topic Language
 * @topic Access
 *
 * nominal // Nominal PublicFieldReadWrite execution path.
 * boundary // Boundary reference parameter path for PublicFieldReadWrite.
 * hierarchy // Class hierarchy interaction for PublicFieldReadWrite.
 * loop-accum // Control-flow loop accumulation for PublicFieldReadWrite.
 */
/**
 * @begin nominal
 * @summary Nominal PublicFieldReadWrite execution path.
 * @topic Language
 */
struct FT1_Access_PublicFieldReadWrite_1_Data
{
	int32 Base = 1;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Access_PublicFieldReadWrite_1_Nominal()
{
	FT1_Access_PublicFieldReadWrite_1_Data D;
	int32 Sum = D.Accum(2);
	return Sum == 3 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for PublicFieldReadWrite.
 * @topic Language
 */
int32 Helper_T1_Access_PublicFieldReadWrite_1_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 1;
	return Result - Input;
}
bool Run_T1_Access_PublicFieldReadWrite_1_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Access_PublicFieldReadWrite_1_Boundary(6, OutVal);
	return OutVal == 13 && Diff == 7;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for PublicFieldReadWrite.
 * @topic Language
 */
class CT1_Access_PublicFieldReadWrite_1_Base
{
	int32 Tag = 1;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Access_PublicFieldReadWrite_1_Derived : CT1_Access_PublicFieldReadWrite_1_Base
{
	int32 Eval(int32 X) const override { return CT1_Access_PublicFieldReadWrite_1_Base::Eval(X) * 2; }
}
bool Run_T1_Access_PublicFieldReadWrite_1_Hierarchy()
{
	CT1_Access_PublicFieldReadWrite_1_Base@ Obj = CT1_Access_PublicFieldReadWrite_1_Derived();
	return Obj.Eval(4) == 10;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for PublicFieldReadWrite.
 * @topic Language
 */
int32 Run_T1_Access_PublicFieldReadWrite_1_LoopAccum()
{
	int32 Acc = 1;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 8 ? Acc : -1;
}
/** @end */
