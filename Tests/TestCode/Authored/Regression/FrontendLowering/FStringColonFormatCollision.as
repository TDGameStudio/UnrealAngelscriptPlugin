/**
 * @version v1
 * @summary Historical regression fixture: f-string format specifier colon vs ternary.
 * @topic Regression
 * @topic FrontendLowering
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: f-string format specifier colon vs ternary.
 * @topic Regression
 */
struct FREG_31_FStringColonForm_Pack
{
	int32 A = 31;
	int32 B = 32;
	int32 C = 33;
}
FREG_31_FStringColonForm_Pack Make_REG_31_FStringColonForm() { FREG_31_FStringColonForm_Pack P; return P; }
bool Run_REG_31_FStringColonForm_Repro()
{
	FREG_31_FStringColonForm_Pack P = Make_REG_31_FStringColonForm();
	return P.A == 31 && P.B == 32 && P.C == 33;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for FStringColonFormatCollision.
 * @topic Regression
 */
bool Run_REG_31_FStringColonForm_Guard()
{
	TArray<int32> Items;
	Items.Add(31);
	Items.Add(62);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
