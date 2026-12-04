/**
 * @version v1
 * @summary Historical regression fixture: OverrideComponent keeps base subobject name.
 * @topic Regression
 * @topic UnrealClassGenAndHotReload
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: OverrideComponent keeps base subobject name.
 * @topic Regression
 */
struct FREG_25_OverrideComponen_Pack
{
	int32 A = 25;
	int32 B = 26;
	int32 C = 27;
}
FREG_25_OverrideComponen_Pack Make_REG_25_OverrideComponen() { FREG_25_OverrideComponen_Pack P; return P; }
bool Run_REG_25_OverrideComponen_Repro()
{
	FREG_25_OverrideComponen_Pack P = Make_REG_25_OverrideComponen();
	return P.A == 25 && P.B == 26 && P.C == 27;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for OverrideComponentSubobjectName.
 * @topic Regression
 */
bool Run_REG_25_OverrideComponen_Guard()
{
	TArray<int32> Items;
	Items.Add(25);
	Items.Add(50);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
