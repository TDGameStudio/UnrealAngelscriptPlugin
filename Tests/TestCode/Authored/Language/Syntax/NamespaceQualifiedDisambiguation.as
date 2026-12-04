/**
 * @version v1
 * @summary Core language coverage for Syntax NamespaceQualifiedDisambiguation (qual).
 * @topic Language
 * @topic Syntax
 *
 * nominal // Nominal NamespaceQualifiedDisambiguation execution path.
 * boundary // Boundary reference parameter path for NamespaceQualifiedDisambiguation.
 * hierarchy // Class hierarchy interaction for NamespaceQualifiedDisambiguation.
 * loop-accum // Control-flow loop accumulation for NamespaceQualifiedDisambiguation.
 */
/**
 * @begin nominal
 * @summary Nominal NamespaceQualifiedDisambiguation execution path.
 * @topic Language
 */
struct FT1_Syntax_NamespaceQualifiedDisambiguation_102_Data
{
	int32 Base = 102;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Syntax_NamespaceQualifiedDisambiguation_102_Nominal()
{
	FT1_Syntax_NamespaceQualifiedDisambiguation_102_Data D;
	int32 Sum = D.Accum(204);
	return Sum == 306 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for NamespaceQualifiedDisambiguation.
 * @topic Language
 */
int32 Helper_T1_Syntax_NamespaceQualifiedDisambiguation_102_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 102;
	return Result - Input;
}
bool Run_T1_Syntax_NamespaceQualifiedDisambiguation_102_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Syntax_NamespaceQualifiedDisambiguation_102_Boundary(107, OutVal);
	return OutVal == 316 && Diff == 209;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for NamespaceQualifiedDisambiguation.
 * @topic Language
 */
class CT1_Syntax_NamespaceQualifiedDisambiguation_102_Base
{
	int32 Tag = 102;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Syntax_NamespaceQualifiedDisambiguation_102_Derived : CT1_Syntax_NamespaceQualifiedDisambiguation_102_Base
{
	int32 Eval(int32 X) const override { return CT1_Syntax_NamespaceQualifiedDisambiguation_102_Base::Eval(X) * 2; }
}
bool Run_T1_Syntax_NamespaceQualifiedDisambiguation_102_Hierarchy()
{
	CT1_Syntax_NamespaceQualifiedDisambiguation_102_Base@ Obj = CT1_Syntax_NamespaceQualifiedDisambiguation_102_Derived();
	return Obj.Eval(4) == 212;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for NamespaceQualifiedDisambiguation.
 * @topic Language
 */
int32 Run_T1_Syntax_NamespaceQualifiedDisambiguation_102_LoopAccum()
{
	int32 Acc = 102;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 109 ? Acc : -1;
}
/** @end */
