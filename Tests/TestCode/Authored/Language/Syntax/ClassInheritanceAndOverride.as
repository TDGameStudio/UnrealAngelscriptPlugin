/**
 * @version v1
 * @summary Core language coverage for Syntax ClassInheritanceAndOverride (class).
 * @topic Language
 * @topic Syntax
 *
 * nominal // Nominal ClassInheritanceAndOverride execution path.
 * boundary // Boundary reference parameter path for ClassInheritanceAndOverride.
 * hierarchy // Class hierarchy interaction for ClassInheritanceAndOverride.
 * loop-accum // Control-flow loop accumulation for ClassInheritanceAndOverride.
 */
/**
 * @begin nominal
 * @summary Nominal ClassInheritanceAndOverride execution path.
 * @topic Language
 */
struct FT1_Syntax_ClassInheritanceAndOverride_107_Data
{
	int32 Base = 107;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Syntax_ClassInheritanceAndOverride_107_Nominal()
{
	FT1_Syntax_ClassInheritanceAndOverride_107_Data D;
	int32 Sum = D.Accum(214);
	return Sum == 321 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for ClassInheritanceAndOverride.
 * @topic Language
 */
int32 Helper_T1_Syntax_ClassInheritanceAndOverride_107_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 107;
	return Result - Input;
}
bool Run_T1_Syntax_ClassInheritanceAndOverride_107_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Syntax_ClassInheritanceAndOverride_107_Boundary(112, OutVal);
	return OutVal == 331 && Diff == 219;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for ClassInheritanceAndOverride.
 * @topic Language
 */
class CT1_Syntax_ClassInheritanceAndOverride_107_Base
{
	int32 Tag = 107;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Syntax_ClassInheritanceAndOverride_107_Derived : CT1_Syntax_ClassInheritanceAndOverride_107_Base
{
	int32 Eval(int32 X) const override { return CT1_Syntax_ClassInheritanceAndOverride_107_Base::Eval(X) * 2; }
}
bool Run_T1_Syntax_ClassInheritanceAndOverride_107_Hierarchy()
{
	CT1_Syntax_ClassInheritanceAndOverride_107_Base@ Obj = CT1_Syntax_ClassInheritanceAndOverride_107_Derived();
	return Obj.Eval(4) == 222;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for ClassInheritanceAndOverride.
 * @topic Language
 */
int32 Run_T1_Syntax_ClassInheritanceAndOverride_107_LoopAccum()
{
	int32 Acc = 107;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 114 ? Acc : -1;
}
/** @end */
