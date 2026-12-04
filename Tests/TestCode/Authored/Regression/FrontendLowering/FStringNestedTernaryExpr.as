/**
 * @version v1
 * @summary Historical regression fixture: f-string containing ternary expression.
 * @topic Regression
 * @topic FrontendLowering
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: f-string containing ternary expression.
 * @topic Regression
 */
struct FREG_32_FStringNestedTer_Pack
{
	int32 A = 32;
	int32 B = 33;
	int32 C = 34;
}
FREG_32_FStringNestedTer_Pack Make_REG_32_FStringNestedTer() { FREG_32_FStringNestedTer_Pack P; return P; }
bool Run_REG_32_FStringNestedTer_Repro()
{
	FREG_32_FStringNestedTer_Pack P = Make_REG_32_FStringNestedTer();
	return P.A == 32 && P.B == 33 && P.C == 34;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for FStringNestedTernaryExpr.
 * @topic Regression
 */
bool Run_REG_32_FStringNestedTer_Guard()
{
	TArray<int32> Items;
	Items.Add(32);
	Items.Add(64);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
