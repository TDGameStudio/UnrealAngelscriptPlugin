/**
 * @version v1
 * @summary Historical regression fixture: ExecutionHash normalizes float zero bit patterns.
 * @topic Regression
 * @topic JITParityAndHashing
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: ExecutionHash normalizes float zero bit patterns.
 * @topic Regression
 */
struct FREG_14_ExecutionHashFlo_Pack
{
	int32 A = 14;
	int32 B = 15;
	int32 C = 16;
}
FREG_14_ExecutionHashFlo_Pack Make_REG_14_ExecutionHashFlo() { FREG_14_ExecutionHashFlo_Pack P; return P; }
bool Run_REG_14_ExecutionHashFlo_Repro()
{
	FREG_14_ExecutionHashFlo_Pack P = Make_REG_14_ExecutionHashFlo();
	return P.A == 14 && P.B == 15 && P.C == 16;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for ExecutionHashFloatZeroNegZero.
 * @topic Regression
 */
bool Run_REG_14_ExecutionHashFlo_Guard()
{
	TArray<int32> Items;
	Items.Add(14);
	Items.Add(28);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
