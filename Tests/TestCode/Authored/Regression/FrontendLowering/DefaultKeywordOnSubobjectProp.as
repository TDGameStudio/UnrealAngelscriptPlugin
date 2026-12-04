/**
 * @version v1
 * @summary Historical regression fixture: default statement targeting nested component.
 * @topic Regression
 * @topic FrontendLowering
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: default statement targeting nested component.
 * @topic Regression
 */
struct FREG_33_DefaultKeywordOn_Pack
{
	int32 A = 33;
	int32 B = 34;
	int32 C = 35;
}
FREG_33_DefaultKeywordOn_Pack Make_REG_33_DefaultKeywordOn() { FREG_33_DefaultKeywordOn_Pack P; return P; }
bool Run_REG_33_DefaultKeywordOn_Repro()
{
	FREG_33_DefaultKeywordOn_Pack P = Make_REG_33_DefaultKeywordOn();
	return P.A == 33 && P.B == 34 && P.C == 35;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for DefaultKeywordOnSubobjectProp.
 * @topic Regression
 */
bool Run_REG_33_DefaultKeywordOn_Guard()
{
	TArray<int32> Items;
	Items.Add(33);
	Items.Add(66);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
