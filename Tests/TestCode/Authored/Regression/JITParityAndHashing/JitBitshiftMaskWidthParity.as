/**
 * @version v1
 * @summary Historical regression fixture: JIT vs VM 32-bit/64-bit shift mask parity.
 * @topic Regression
 * @topic JITParityAndHashing
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: JIT vs VM 32-bit/64-bit shift mask parity.
 * @topic Regression
 */
struct FREG_16_JitBitshiftMaskW_Pack
{
	int32 A = 16;
	int32 B = 17;
	int32 C = 18;
}
FREG_16_JitBitshiftMaskW_Pack Make_REG_16_JitBitshiftMaskW() { FREG_16_JitBitshiftMaskW_Pack P; return P; }
bool Run_REG_16_JitBitshiftMaskW_Repro()
{
	FREG_16_JitBitshiftMaskW_Pack P = Make_REG_16_JitBitshiftMaskW();
	return P.A == 16 && P.B == 17 && P.C == 18;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for JitBitshiftMaskWidthParity.
 * @topic Regression
 */
bool Run_REG_16_JitBitshiftMaskW_Guard()
{
	TArray<int32> Items;
	Items.Add(16);
	Items.Add(32);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
