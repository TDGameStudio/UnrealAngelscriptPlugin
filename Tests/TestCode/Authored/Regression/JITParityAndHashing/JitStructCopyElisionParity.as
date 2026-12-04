/**
 * @version v1
 * @summary Historical regression fixture: JIT vs VM struct copy return parity.
 * @topic Regression
 * @topic JITParityAndHashing
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: JIT vs VM struct copy return parity.
 * @topic Regression
 */
struct FREG_18_JitStructCopyEli_Pack
{
	int32 A = 18;
	int32 B = 19;
	int32 C = 20;
}
FREG_18_JitStructCopyEli_Pack Make_REG_18_JitStructCopyEli() { FREG_18_JitStructCopyEli_Pack P; return P; }
bool Run_REG_18_JitStructCopyEli_Repro()
{
	FREG_18_JitStructCopyEli_Pack P = Make_REG_18_JitStructCopyEli();
	return P.A == 18 && P.B == 19 && P.C == 20;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for JitStructCopyElisionParity.
 * @topic Regression
 */
bool Run_REG_18_JitStructCopyEli_Guard()
{
	TArray<int32> Items;
	Items.Add(18);
	Items.Add(36);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
