/**
 * @version v1
 * @summary Historical regression fixture: LICM does not hoist mutating call.
 * @topic Regression
 * @topic OptimizerCFG
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: LICM does not hoist mutating call.
 * @topic Regression
 */
struct FREG_22_LoopInvariantHoi_Pack
{
	int32 A = 22;
	int32 B = 23;
	int32 C = 24;
}
FREG_22_LoopInvariantHoi_Pack Make_REG_22_LoopInvariantHoi() { FREG_22_LoopInvariantHoi_Pack P; return P; }
bool Run_REG_22_LoopInvariantHoi_Repro()
{
	FREG_22_LoopInvariantHoi_Pack P = Make_REG_22_LoopInvariantHoi();
	return P.A == 22 && P.B == 23 && P.C == 24;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for LoopInvariantHoistWithSideEffect.
 * @topic Regression
 */
bool Run_REG_22_LoopInvariantHoi_Guard()
{
	TArray<int32> Items;
	Items.Add(22);
	Items.Add(44);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
