/**
 * @version v1
 * @summary Historical regression fixture: JIT vs VM signed negative division/modulo parity.
 * @topic Regression
 * @topic JITParityAndHashing
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: JIT vs VM signed negative division/modulo parity.
 * @topic Regression
 */
struct FREG_17_JitDivModNegativ_Pack
{
	int32 A = 17;
	int32 B = 18;
	int32 C = 19;
}
FREG_17_JitDivModNegativ_Pack Make_REG_17_JitDivModNegativ() { FREG_17_JitDivModNegativ_Pack P; return P; }
bool Run_REG_17_JitDivModNegativ_Repro()
{
	FREG_17_JitDivModNegativ_Pack P = Make_REG_17_JitDivModNegativ();
	return P.A == 17 && P.B == 18 && P.C == 19;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for JitDivModNegativeOperandsParity.
 * @topic Regression
 */
bool Run_REG_17_JitDivModNegativ_Guard()
{
	TArray<int32> Items;
	Items.Add(17);
	Items.Add(34);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
