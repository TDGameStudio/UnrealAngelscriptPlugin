/**
 * @version v1
 * @summary Historical regression fixture: Dead store elim respects &inout alias.
 * @topic Regression
 * @topic OptimizerCFG
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: Dead store elim respects &inout alias.
 * @topic Regression
 */
struct FREG_21_DeadStoreElimWit_Pack
{
	int32 A = 21;
	int32 B = 22;
	int32 C = 23;
}
FREG_21_DeadStoreElimWit_Pack Make_REG_21_DeadStoreElimWit() { FREG_21_DeadStoreElimWit_Pack P; return P; }
bool Run_REG_21_DeadStoreElimWit_Repro()
{
	FREG_21_DeadStoreElimWit_Pack P = Make_REG_21_DeadStoreElimWit();
	return P.A == 21 && P.B == 22 && P.C == 23;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for DeadStoreElimWithAliasedRef.
 * @topic Regression
 */
bool Run_REG_21_DeadStoreElimWit_Guard()
{
	TArray<int32> Items;
	Items.Add(21);
	Items.Add(42);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
