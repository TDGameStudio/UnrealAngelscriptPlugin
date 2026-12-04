/**
 * @version v1
 * @summary Core language coverage for Syntax ConstGlobalAndLocalVariables (const).
 * @topic Language
 * @topic Syntax
 *
 * nominal // Nominal ConstGlobalAndLocalVariables execution path.
 * boundary // Boundary reference parameter path for ConstGlobalAndLocalVariables.
 * hierarchy // Class hierarchy interaction for ConstGlobalAndLocalVariables.
 * loop-accum // Control-flow loop accumulation for ConstGlobalAndLocalVariables.
 */
/**
 * @begin nominal
 * @summary Nominal ConstGlobalAndLocalVariables execution path.
 * @topic Language
 */
struct FT1_Syntax_ConstGlobalAndLocalVariables_111_Data
{
	int32 Base = 111;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Syntax_ConstGlobalAndLocalVariables_111_Nominal()
{
	FT1_Syntax_ConstGlobalAndLocalVariables_111_Data D;
	int32 Sum = D.Accum(222);
	return Sum == 333 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for ConstGlobalAndLocalVariables.
 * @topic Language
 */
int32 Helper_T1_Syntax_ConstGlobalAndLocalVariables_111_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 111;
	return Result - Input;
}
bool Run_T1_Syntax_ConstGlobalAndLocalVariables_111_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Syntax_ConstGlobalAndLocalVariables_111_Boundary(116, OutVal);
	return OutVal == 343 && Diff == 227;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for ConstGlobalAndLocalVariables.
 * @topic Language
 */
class CT1_Syntax_ConstGlobalAndLocalVariables_111_Base
{
	int32 Tag = 111;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Syntax_ConstGlobalAndLocalVariables_111_Derived : CT1_Syntax_ConstGlobalAndLocalVariables_111_Base
{
	int32 Eval(int32 X) const override { return CT1_Syntax_ConstGlobalAndLocalVariables_111_Base::Eval(X) * 2; }
}
bool Run_T1_Syntax_ConstGlobalAndLocalVariables_111_Hierarchy()
{
	CT1_Syntax_ConstGlobalAndLocalVariables_111_Base@ Obj = CT1_Syntax_ConstGlobalAndLocalVariables_111_Derived();
	return Obj.Eval(4) == 230;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for ConstGlobalAndLocalVariables.
 * @topic Language
 */
int32 Run_T1_Syntax_ConstGlobalAndLocalVariables_111_LoopAccum()
{
	int32 Acc = 111;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 118 ? Acc : -1;
}
/** @end */
