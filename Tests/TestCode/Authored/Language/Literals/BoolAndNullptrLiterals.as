/**
 * @version v1
 * @summary Core language coverage for Literals BoolAndNullptrLiterals (bool).
 * @topic Language
 * @topic Literals
 *
 * nominal // Nominal BoolAndNullptrLiterals execution path.
 * boundary // Boundary reference parameter path for BoolAndNullptrLiterals.
 * hierarchy // Class hierarchy interaction for BoolAndNullptrLiterals.
 * loop-accum // Control-flow loop accumulation for BoolAndNullptrLiterals.
 */
/**
 * @begin nominal
 * @summary Nominal BoolAndNullptrLiterals execution path.
 * @topic Language
 */
struct FT1_Literals_BoolAndNullptrLiterals_97_Data
{
	int32 Base = 97;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Literals_BoolAndNullptrLiterals_97_Nominal()
{
	FT1_Literals_BoolAndNullptrLiterals_97_Data D;
	int32 Sum = D.Accum(194);
	return Sum == 291 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for BoolAndNullptrLiterals.
 * @topic Language
 */
int32 Helper_T1_Literals_BoolAndNullptrLiterals_97_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 97;
	return Result - Input;
}
bool Run_T1_Literals_BoolAndNullptrLiterals_97_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Literals_BoolAndNullptrLiterals_97_Boundary(102, OutVal);
	return OutVal == 301 && Diff == 199;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for BoolAndNullptrLiterals.
 * @topic Language
 */
class CT1_Literals_BoolAndNullptrLiterals_97_Base
{
	int32 Tag = 97;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Literals_BoolAndNullptrLiterals_97_Derived : CT1_Literals_BoolAndNullptrLiterals_97_Base
{
	int32 Eval(int32 X) const override { return CT1_Literals_BoolAndNullptrLiterals_97_Base::Eval(X) * 2; }
}
bool Run_T1_Literals_BoolAndNullptrLiterals_97_Hierarchy()
{
	CT1_Literals_BoolAndNullptrLiterals_97_Base@ Obj = CT1_Literals_BoolAndNullptrLiterals_97_Derived();
	return Obj.Eval(4) == 202;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for BoolAndNullptrLiterals.
 * @topic Language
 */
int32 Run_T1_Literals_BoolAndNullptrLiterals_97_LoopAccum()
{
	int32 Acc = 97;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 104 ? Acc : -1;
}
/** @end */
