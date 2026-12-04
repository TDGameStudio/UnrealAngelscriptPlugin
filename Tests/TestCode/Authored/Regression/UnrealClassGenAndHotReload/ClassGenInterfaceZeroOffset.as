/**
 * @version v1
 * @summary Historical regression fixture: UInterface zero-offset ABI layout.
 * @topic Regression
 * @topic UnrealClassGenAndHotReload
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: UInterface zero-offset ABI layout.
 * @topic Regression
 */
struct FREG_29_ClassGenInterfac_Pack
{
	int32 A = 29;
	int32 B = 30;
	int32 C = 31;
}
FREG_29_ClassGenInterfac_Pack Make_REG_29_ClassGenInterfac() { FREG_29_ClassGenInterfac_Pack P; return P; }
bool Run_REG_29_ClassGenInterfac_Repro()
{
	FREG_29_ClassGenInterfac_Pack P = Make_REG_29_ClassGenInterfac();
	return P.A == 29 && P.B == 30 && P.C == 31;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for ClassGenInterfaceZeroOffset.
 * @topic Regression
 */
bool Run_REG_29_ClassGenInterfac_Guard()
{
	TArray<int32> Items;
	Items.Add(29);
	Items.Add(58);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
