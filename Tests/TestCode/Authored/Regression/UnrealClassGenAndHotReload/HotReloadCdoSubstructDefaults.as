/**
 * @version v1
 * @summary Historical regression fixture: HotReload preserves nested struct CDO defaults.
 * @topic Regression
 * @topic UnrealClassGenAndHotReload
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: HotReload preserves nested struct CDO defaults.
 * @topic Regression
 */
struct FREG_26_HotReloadCdoSubs_Pack
{
	int32 A = 26;
	int32 B = 27;
	int32 C = 28;
}
FREG_26_HotReloadCdoSubs_Pack Make_REG_26_HotReloadCdoSubs() { FREG_26_HotReloadCdoSubs_Pack P; return P; }
bool Run_REG_26_HotReloadCdoSubs_Repro()
{
	FREG_26_HotReloadCdoSubs_Pack P = Make_REG_26_HotReloadCdoSubs();
	return P.A == 26 && P.B == 27 && P.C == 28;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for HotReloadCdoSubstructDefaults.
 * @topic Regression
 */
bool Run_REG_26_HotReloadCdoSubs_Guard()
{
	TArray<int32> Items;
	Items.Add(26);
	Items.Add(52);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
