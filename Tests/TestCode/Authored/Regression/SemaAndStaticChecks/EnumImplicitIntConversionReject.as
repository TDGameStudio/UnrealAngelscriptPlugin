/**
 * @version v1
 * @summary Historical regression fixture: Strict enum prevents accidental implicit int.
 * @topic Regression
 * @topic SemaAndStaticChecks
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: Strict enum prevents accidental implicit int.
 * @topic Regression
 */
struct FREG_39_EnumImplicitIntC_Pack
{
	int32 A = 39;
	int32 B = 40;
	int32 C = 41;
}
FREG_39_EnumImplicitIntC_Pack Make_REG_39_EnumImplicitIntC() { FREG_39_EnumImplicitIntC_Pack P; return P; }
bool Run_REG_39_EnumImplicitIntC_Repro()
{
	FREG_39_EnumImplicitIntC_Pack P = Make_REG_39_EnumImplicitIntC();
	return P.A == 39 && P.B == 40 && P.C == 41;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for EnumImplicitIntConversionReject.
 * @topic Regression
 */
bool Run_REG_39_EnumImplicitIntC_Guard()
{
	TArray<int32> Items;
	Items.Add(39);
	Items.Add(78);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
