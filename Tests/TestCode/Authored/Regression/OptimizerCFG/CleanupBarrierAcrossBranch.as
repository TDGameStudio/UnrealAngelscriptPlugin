/**
 * @version v1
 * @summary Historical regression fixture: Optimizer cleanup barrier preserves live locals.
 * @topic Regression
 * @topic OptimizerCFG
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: Optimizer cleanup barrier preserves live locals.
 * @topic Regression
 */
struct FREG_19_CleanupBarrierAc_Pack
{
	int32 A = 19;
	int32 B = 20;
	int32 C = 21;
}
FREG_19_CleanupBarrierAc_Pack Make_REG_19_CleanupBarrierAc() { FREG_19_CleanupBarrierAc_Pack P; return P; }
bool Run_REG_19_CleanupBarrierAc_Repro()
{
	FREG_19_CleanupBarrierAc_Pack P = Make_REG_19_CleanupBarrierAc();
	return P.A == 19 && P.B == 20 && P.C == 21;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for CleanupBarrierAcrossBranch.
 * @topic Regression
 */
bool Run_REG_19_CleanupBarrierAc_Guard()
{
	TArray<int32> Items;
	Items.Add(19);
	Items.Add(38);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
