/**
 * @version v1
 * @summary Historical regression fixture: Optimizer preserves 0x100 mask beyond uint8.
 * @topic Regression
 * @topic OptimizerCFG
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: Optimizer preserves 0x100 mask beyond uint8.
 * @topic Regression
 */
struct FREG_20_LowByteMask0x100_Pack
{
	int32 A = 20;
	int32 B = 21;
	int32 C = 22;
}
FREG_20_LowByteMask0x100_Pack Make_REG_20_LowByteMask0x100() { FREG_20_LowByteMask0x100_Pack P; return P; }
bool Run_REG_20_LowByteMask0x100_Repro()
{
	FREG_20_LowByteMask0x100_Pack P = Make_REG_20_LowByteMask0x100();
	return P.A == 20 && P.B == 21 && P.C == 22;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for LowByteMask0x100Preserved.
 * @topic Regression
 */
bool Run_REG_20_LowByteMask0x100_Guard()
{
	TArray<int32> Items;
	Items.Add(20);
	Items.Add(40);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
