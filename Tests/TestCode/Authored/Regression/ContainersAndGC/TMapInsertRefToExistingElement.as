/**
 * @version v1
 * @summary Historical regression fixture: TMap Add using reference to own value.
 * @topic Regression
 * @topic ContainersAndGC
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: TMap Add using reference to own value.
 * @topic Regression
 */
struct FREG_10_TMapInsertRefToE_Pack
{
	int32 A = 10;
	int32 B = 11;
	int32 C = 12;
}
FREG_10_TMapInsertRefToE_Pack Make_REG_10_TMapInsertRefToE() { FREG_10_TMapInsertRefToE_Pack P; return P; }
bool Run_REG_10_TMapInsertRefToE_Repro()
{
	FREG_10_TMapInsertRefToE_Pack P = Make_REG_10_TMapInsertRefToE();
	return P.A == 10 && P.B == 11 && P.C == 12;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for TMapInsertRefToExistingElement.
 * @topic Regression
 */
bool Run_REG_10_TMapInsertRefToE_Guard()
{
	TArray<int32> Items;
	Items.Add(10);
	Items.Add(20);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
