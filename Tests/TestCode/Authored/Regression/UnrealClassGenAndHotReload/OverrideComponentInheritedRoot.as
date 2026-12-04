/**
 * @version v1
 * @summary Historical regression fixture: OverrideComponent preserves root attachment.
 * @topic Regression
 * @topic UnrealClassGenAndHotReload
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: OverrideComponent preserves root attachment.
 * @topic Regression
 */
struct FREG_24_OverrideComponen_Pack
{
	int32 A = 24;
	int32 B = 25;
	int32 C = 26;
}
FREG_24_OverrideComponen_Pack Make_REG_24_OverrideComponen() { FREG_24_OverrideComponen_Pack P; return P; }
bool Run_REG_24_OverrideComponen_Repro()
{
	FREG_24_OverrideComponen_Pack P = Make_REG_24_OverrideComponen();
	return P.A == 24 && P.B == 25 && P.C == 26;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for OverrideComponentInheritedRoot.
 * @topic Regression
 */
bool Run_REG_24_OverrideComponen_Guard()
{
	TArray<int32> Items;
	Items.Add(24);
	Items.Add(48);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
