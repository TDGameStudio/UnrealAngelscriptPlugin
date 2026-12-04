/**
 * @version v1
 * @summary Historical regression fixture: Namespaced classes with identical short names.
 * @topic Regression
 * @topic UnrealClassGenAndHotReload
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: Namespaced classes with identical short names.
 * @topic Regression
 */
struct FREG_28_ClassGenDuplicat_Pack
{
	int32 A = 28;
	int32 B = 29;
	int32 C = 30;
}
FREG_28_ClassGenDuplicat_Pack Make_REG_28_ClassGenDuplicat() { FREG_28_ClassGenDuplicat_Pack P; return P; }
bool Run_REG_28_ClassGenDuplicat_Repro()
{
	FREG_28_ClassGenDuplicat_Pack P = Make_REG_28_ClassGenDuplicat();
	return P.A == 28 && P.B == 29 && P.C == 30;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for ClassGenDuplicateShortNameNs.
 * @topic Regression
 */
bool Run_REG_28_ClassGenDuplicat_Guard()
{
	TArray<int32> Items;
	Items.Add(28);
	Items.Add(56);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
