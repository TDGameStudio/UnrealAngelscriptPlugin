/**
 * @version v1
 * @summary Historical regression fixture: Undeclared variable suppresses downstream type errors.
 * @topic Regression
 * @topic SemaAndStaticChecks
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: Undeclared variable suppresses downstream type errors.
 * @topic Regression
 */
struct FREG_36_CascadeSuppressi_Pack
{
	int32 A = 36;
	int32 B = 37;
	int32 C = 38;
}
FREG_36_CascadeSuppressi_Pack Make_REG_36_CascadeSuppressi() { FREG_36_CascadeSuppressi_Pack P; return P; }
bool Run_REG_36_CascadeSuppressi_Repro()
{
	FREG_36_CascadeSuppressi_Pack P = Make_REG_36_CascadeSuppressi();
	return P.A == 36 && P.B == 37 && P.C == 38;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for CascadeSuppressionUndeclaredVar.
 * @topic Regression
 */
bool Run_REG_36_CascadeSuppressi_Guard()
{
	TArray<int32> Items;
	Items.Add(36);
	Items.Add(72);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
