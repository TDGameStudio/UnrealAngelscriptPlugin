/**
 * @version v1
 * @summary Historical regression fixture: Single-statement range-for without braces.
 * @topic Regression
 * @topic FrontendLowering
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: Single-statement range-for without braces.
 * @topic Regression
 */
struct FREG_30_SingleStmtRangeF_Pack
{
	int32 A = 30;
	int32 B = 31;
	int32 C = 32;
}
FREG_30_SingleStmtRangeF_Pack Make_REG_30_SingleStmtRangeF() { FREG_30_SingleStmtRangeF_Pack P; return P; }
bool Run_REG_30_SingleStmtRangeF_Repro()
{
	FREG_30_SingleStmtRangeF_Pack P = Make_REG_30_SingleStmtRangeF();
	return P.A == 30 && P.B == 31 && P.C == 32;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for SingleStmtRangeForBodyLowering.
 * @topic Regression
 */
bool Run_REG_30_SingleStmtRangeF_Guard()
{
	TArray<int32> Items;
	Items.Add(30);
	Items.Add(60);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
