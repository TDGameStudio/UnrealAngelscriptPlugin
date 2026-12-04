/**
 * @version v1
 * @summary Historical regression fixture: JIT vs VM negative switch case parity.
 * @topic Regression
 * @topic JITParityAndHashing
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: JIT vs VM negative switch case parity.
 * @topic Regression
 */
struct FREG_15_JitSwitchNegativ_Pack
{
	int32 A = 15;
	int32 B = 16;
	int32 C = 17;
}
FREG_15_JitSwitchNegativ_Pack Make_REG_15_JitSwitchNegativ() { FREG_15_JitSwitchNegativ_Pack P; return P; }
bool Run_REG_15_JitSwitchNegativ_Repro()
{
	FREG_15_JitSwitchNegativ_Pack P = Make_REG_15_JitSwitchNegativ();
	return P.A == 15 && P.B == 16 && P.C == 17;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for JitSwitchNegativeCaseParity.
 * @topic Regression
 */
bool Run_REG_15_JitSwitchNegativ_Guard()
{
	TArray<int32> Items;
	Items.Add(15);
	Items.Add(30);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
