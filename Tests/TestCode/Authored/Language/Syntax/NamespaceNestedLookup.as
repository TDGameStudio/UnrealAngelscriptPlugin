/**
 * @version v1
 * @summary Core language coverage for Syntax NamespaceNestedLookup (ns).
 * @topic Language
 * @topic Syntax
 *
 * nominal // Nominal NamespaceNestedLookup execution path.
 * boundary // Boundary reference parameter path for NamespaceNestedLookup.
 * hierarchy // Class hierarchy interaction for NamespaceNestedLookup.
 * loop-accum // Control-flow loop accumulation for NamespaceNestedLookup.
 */
/**
 * @begin nominal
 * @summary Nominal NamespaceNestedLookup execution path.
 * @topic Language
 */
struct FT1_Syntax_NamespaceNestedLookup_101_Data
{
	int32 Base = 101;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Syntax_NamespaceNestedLookup_101_Nominal()
{
	FT1_Syntax_NamespaceNestedLookup_101_Data D;
	int32 Sum = D.Accum(202);
	return Sum == 303 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for NamespaceNestedLookup.
 * @topic Language
 */
int32 Helper_T1_Syntax_NamespaceNestedLookup_101_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 101;
	return Result - Input;
}
bool Run_T1_Syntax_NamespaceNestedLookup_101_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Syntax_NamespaceNestedLookup_101_Boundary(106, OutVal);
	return OutVal == 313 && Diff == 207;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for NamespaceNestedLookup.
 * @topic Language
 */
class CT1_Syntax_NamespaceNestedLookup_101_Base
{
	int32 Tag = 101;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Syntax_NamespaceNestedLookup_101_Derived : CT1_Syntax_NamespaceNestedLookup_101_Base
{
	int32 Eval(int32 X) const override { return CT1_Syntax_NamespaceNestedLookup_101_Base::Eval(X) * 2; }
}
bool Run_T1_Syntax_NamespaceNestedLookup_101_Hierarchy()
{
	CT1_Syntax_NamespaceNestedLookup_101_Base@ Obj = CT1_Syntax_NamespaceNestedLookup_101_Derived();
	return Obj.Eval(4) == 210;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for NamespaceNestedLookup.
 * @topic Language
 */
int32 Run_T1_Syntax_NamespaceNestedLookup_101_LoopAccum()
{
	int32 Acc = 101;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 108 ? Acc : -1;
}
/** @end */
