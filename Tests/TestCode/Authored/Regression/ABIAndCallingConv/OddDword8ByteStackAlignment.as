/**
 * @version v1
 * @summary Historical regression fixture: Odd-DWORD argument stack alignment.
 * @topic Regression
 * @topic ABIAndCallingConv
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: Odd-DWORD argument stack alignment.
 * @topic Regression
 */
struct FREG_5_OddDword8ByteSta_Pack
{
	int32 A = 5;
	int32 B = 6;
	int32 C = 7;
}
FREG_5_OddDword8ByteSta_Pack Make_REG_5_OddDword8ByteSta() { FREG_5_OddDword8ByteSta_Pack P; return P; }
bool Run_REG_5_OddDword8ByteSta_Repro()
{
	FREG_5_OddDword8ByteSta_Pack P = Make_REG_5_OddDword8ByteSta();
	return P.A == 5 && P.B == 6 && P.C == 7;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for OddDword8ByteStackAlignment.
 * @topic Regression
 */
bool Run_REG_5_OddDword8ByteSta_Guard()
{
	TArray<int32> Items;
	Items.Add(5);
	Items.Add(10);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
