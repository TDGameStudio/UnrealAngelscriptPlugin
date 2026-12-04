/**
 * @version v1
 * @summary Core language coverage for Destructors TemporaryExpressionEndOfStmt (temp).
 * @topic Language
 * @topic Destructors
 *
 * nominal // Nominal TemporaryExpressionEndOfStmt execution path.
 * boundary // Boundary reference parameter path for TemporaryExpressionEndOfStmt.
 * hierarchy // Class hierarchy interaction for TemporaryExpressionEndOfStmt.
 * loop-accum // Control-flow loop accumulation for TemporaryExpressionEndOfStmt.
 */
/**
 * @begin nominal
 * @summary Nominal TemporaryExpressionEndOfStmt execution path.
 * @topic Language
 */
struct FT1_Destructors_TemporaryExpressionEndOfStmt_65_Data
{
	int32 Base = 65;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Destructors_TemporaryExpressionEndOfStmt_65_Nominal()
{
	FT1_Destructors_TemporaryExpressionEndOfStmt_65_Data D;
	int32 Sum = D.Accum(130);
	return Sum == 195 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for TemporaryExpressionEndOfStmt.
 * @topic Language
 */
int32 Helper_T1_Destructors_TemporaryExpressionEndOfStmt_65_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 65;
	return Result - Input;
}
bool Run_T1_Destructors_TemporaryExpressionEndOfStmt_65_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Destructors_TemporaryExpressionEndOfStmt_65_Boundary(70, OutVal);
	return OutVal == 205 && Diff == 135;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for TemporaryExpressionEndOfStmt.
 * @topic Language
 */
class CT1_Destructors_TemporaryExpressionEndOfStmt_65_Base
{
	int32 Tag = 65;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Destructors_TemporaryExpressionEndOfStmt_65_Derived : CT1_Destructors_TemporaryExpressionEndOfStmt_65_Base
{
	int32 Eval(int32 X) const override { return CT1_Destructors_TemporaryExpressionEndOfStmt_65_Base::Eval(X) * 2; }
}
bool Run_T1_Destructors_TemporaryExpressionEndOfStmt_65_Hierarchy()
{
	CT1_Destructors_TemporaryExpressionEndOfStmt_65_Base@ Obj = CT1_Destructors_TemporaryExpressionEndOfStmt_65_Derived();
	return Obj.Eval(4) == 138;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for TemporaryExpressionEndOfStmt.
 * @topic Language
 */
int32 Run_T1_Destructors_TemporaryExpressionEndOfStmt_65_LoopAccum()
{
	int32 Acc = 65;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 72 ? Acc : -1;
}
/** @end */
