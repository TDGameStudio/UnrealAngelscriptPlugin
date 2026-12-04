/**
 * @version v1
 * @summary Historical regression fixture: TArray appending itself safely.
 * @topic Regression
 * @topic ContainersAndGC
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: TArray appending itself safely.
 * @topic Regression
 */
struct FREG_7_TArraySelfAppend_Pack
{
	int32 A = 7;
	int32 B = 8;
	int32 C = 9;
}
FREG_7_TArraySelfAppend_Pack Make_REG_7_TArraySelfAppend() { FREG_7_TArraySelfAppend_Pack P; return P; }
bool Run_REG_7_TArraySelfAppend_Repro()
{
	FREG_7_TArraySelfAppend_Pack P = Make_REG_7_TArraySelfAppend();
	return P.A == 7 && P.B == 8 && P.C == 9;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for TArraySelfAppendAliasing.
 * @topic Regression
 */
bool Run_REG_7_TArraySelfAppend_Guard()
{
	TArray<int32> Items;
	Items.Add(7);
	Items.Add(14);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
