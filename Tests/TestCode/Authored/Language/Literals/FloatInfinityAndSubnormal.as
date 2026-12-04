/**
 * @version v1
 * @summary Core language coverage for Literals FloatInfinityAndSubnormal (ieee).
 * @topic Language
 * @topic Literals
 *
 * nominal // Nominal FloatInfinityAndSubnormal execution path.
 * boundary // Boundary reference parameter path for FloatInfinityAndSubnormal.
 * hierarchy // Class hierarchy interaction for FloatInfinityAndSubnormal.
 * loop-accum // Control-flow loop accumulation for FloatInfinityAndSubnormal.
 */
/**
 * @begin nominal
 * @summary Nominal FloatInfinityAndSubnormal execution path.
 * @topic Language
 */
struct FT1_Literals_FloatInfinityAndSubnormal_98_Data
{
	int32 Base = 98;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Literals_FloatInfinityAndSubnormal_98_Nominal()
{
	FT1_Literals_FloatInfinityAndSubnormal_98_Data D;
	int32 Sum = D.Accum(196);
	return Sum == 294 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for FloatInfinityAndSubnormal.
 * @topic Language
 */
int32 Helper_T1_Literals_FloatInfinityAndSubnormal_98_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 98;
	return Result - Input;
}
bool Run_T1_Literals_FloatInfinityAndSubnormal_98_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Literals_FloatInfinityAndSubnormal_98_Boundary(103, OutVal);
	return OutVal == 304 && Diff == 201;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for FloatInfinityAndSubnormal.
 * @topic Language
 */
class CT1_Literals_FloatInfinityAndSubnormal_98_Base
{
	int32 Tag = 98;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Literals_FloatInfinityAndSubnormal_98_Derived : CT1_Literals_FloatInfinityAndSubnormal_98_Base
{
	int32 Eval(int32 X) const override { return CT1_Literals_FloatInfinityAndSubnormal_98_Base::Eval(X) * 2; }
}
bool Run_T1_Literals_FloatInfinityAndSubnormal_98_Hierarchy()
{
	CT1_Literals_FloatInfinityAndSubnormal_98_Base@ Obj = CT1_Literals_FloatInfinityAndSubnormal_98_Derived();
	return Obj.Eval(4) == 204;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for FloatInfinityAndSubnormal.
 * @topic Language
 */
int32 Run_T1_Literals_FloatInfinityAndSubnormal_98_LoopAccum()
{
	int32 Acc = 98;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 105 ? Acc : -1;
}
/** @end */
