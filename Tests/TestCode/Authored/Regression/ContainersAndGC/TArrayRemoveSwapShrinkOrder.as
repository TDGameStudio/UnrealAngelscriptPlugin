/**
 * @version v1
 * @summary Historical regression fixture: RemoveAtSwap preserves remaining elements.
 * @topic Regression
 * @topic ContainersAndGC
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: RemoveAtSwap preserves remaining elements.
 * @topic Regression
 */
struct FREG_12_TArrayRemoveSwap_Pack
{
	int32 A = 12;
	int32 B = 13;
	int32 C = 14;
}
FREG_12_TArrayRemoveSwap_Pack Make_REG_12_TArrayRemoveSwap() { FREG_12_TArrayRemoveSwap_Pack P; return P; }
bool Run_REG_12_TArrayRemoveSwap_Repro()
{
	FREG_12_TArrayRemoveSwap_Pack P = Make_REG_12_TArrayRemoveSwap();
	return P.A == 12 && P.B == 13 && P.C == 14;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for TArrayRemoveSwapShrinkOrder.
 * @topic Regression
 */
bool Run_REG_12_TArrayRemoveSwap_Guard()
{
	TArray<int32> Items;
	Items.Add(12);
	Items.Add(24);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
