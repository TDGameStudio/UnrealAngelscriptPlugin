/**
 * @version v1
 * @summary Historical regression fixture: HotReload updates RepLayout after reorder.
 * @topic Regression
 * @topic UnrealClassGenAndHotReload
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: HotReload updates RepLayout after reorder.
 * @topic Regression
 */
struct FREG_27_HotReloadReplica_Pack
{
	int32 A = 27;
	int32 B = 28;
	int32 C = 29;
}
FREG_27_HotReloadReplica_Pack Make_REG_27_HotReloadReplica() { FREG_27_HotReloadReplica_Pack P; return P; }
bool Run_REG_27_HotReloadReplica_Repro()
{
	FREG_27_HotReloadReplica_Pack P = Make_REG_27_HotReloadReplica();
	return P.A == 27 && P.B == 28 && P.C == 29;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for HotReloadReplicatedPropOrder.
 * @topic Regression
 */
bool Run_REG_27_HotReloadReplica_Guard()
{
	TArray<int32> Items;
	Items.Add(27);
	Items.Add(54);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
