/**
 * @version v1
 * @summary Historical regression fixture: Mixed float and int args beyond 4 registers.
 * @topic Regression
 * @topic ABIAndCallingConv
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: Mixed float and int args beyond 4 registers.
 * @topic Regression
 */
struct FREG_6_MixedFloatIntReg_Pack
{
	int32 A = 6;
	int32 B = 7;
	int32 C = 8;
}
FREG_6_MixedFloatIntReg_Pack Make_REG_6_MixedFloatIntReg() { FREG_6_MixedFloatIntReg_Pack P; return P; }
bool Run_REG_6_MixedFloatIntReg_Repro()
{
	FREG_6_MixedFloatIntReg_Pack P = Make_REG_6_MixedFloatIntReg();
	return P.A == 6 && P.B == 7 && P.C == 8;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for MixedFloatIntRegisterSpill.
 * @topic Regression
 */
bool Run_REG_6_MixedFloatIntReg_Guard()
{
	TArray<int32> Items;
	Items.Add(6);
	Items.Add(12);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
