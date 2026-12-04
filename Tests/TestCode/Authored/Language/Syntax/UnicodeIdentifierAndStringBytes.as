/**
 * @version v1
 * @summary Core language coverage for Syntax UnicodeIdentifierAndStringBytes (utf8).
 * @topic Language
 * @topic Syntax
 *
 * nominal // Nominal UnicodeIdentifierAndStringBytes execution path.
 * boundary // Boundary reference parameter path for UnicodeIdentifierAndStringBytes.
 * hierarchy // Class hierarchy interaction for UnicodeIdentifierAndStringBytes.
 * loop-accum // Control-flow loop accumulation for UnicodeIdentifierAndStringBytes.
 */
/**
 * @begin nominal
 * @summary Nominal UnicodeIdentifierAndStringBytes execution path.
 * @topic Language
 */
struct FT1_Syntax_UnicodeIdentifierAndStringBytes_115_Data
{
	int32 Base = 115;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Syntax_UnicodeIdentifierAndStringBytes_115_Nominal()
{
	FT1_Syntax_UnicodeIdentifierAndStringBytes_115_Data D;
	int32 Sum = D.Accum(230);
	return Sum == 345 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for UnicodeIdentifierAndStringBytes.
 * @topic Language
 */
int32 Helper_T1_Syntax_UnicodeIdentifierAndStringBytes_115_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 115;
	return Result - Input;
}
bool Run_T1_Syntax_UnicodeIdentifierAndStringBytes_115_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Syntax_UnicodeIdentifierAndStringBytes_115_Boundary(120, OutVal);
	return OutVal == 355 && Diff == 235;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for UnicodeIdentifierAndStringBytes.
 * @topic Language
 */
class CT1_Syntax_UnicodeIdentifierAndStringBytes_115_Base
{
	int32 Tag = 115;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Syntax_UnicodeIdentifierAndStringBytes_115_Derived : CT1_Syntax_UnicodeIdentifierAndStringBytes_115_Base
{
	int32 Eval(int32 X) const override { return CT1_Syntax_UnicodeIdentifierAndStringBytes_115_Base::Eval(X) * 2; }
}
bool Run_T1_Syntax_UnicodeIdentifierAndStringBytes_115_Hierarchy()
{
	CT1_Syntax_UnicodeIdentifierAndStringBytes_115_Base@ Obj = CT1_Syntax_UnicodeIdentifierAndStringBytes_115_Derived();
	return Obj.Eval(4) == 238;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for UnicodeIdentifierAndStringBytes.
 * @topic Language
 */
int32 Run_T1_Syntax_UnicodeIdentifierAndStringBytes_115_LoopAccum()
{
	int32 Acc = 115;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 122 ? Acc : -1;
}
/** @end */
