/**
 * @version v1
 * @summary Historical regression fixture: 8-byte struct return via register vs sret.
 * @topic Regression
 * @topic ABIAndCallingConv
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: 8-byte struct return via register vs sret.
 * @topic Regression
 */
struct FREG_1_MsvcSret8ByteStr_Pack
{
	int32 A = 1;
	int32 B = 2;
	int32 C = 3;
}
FREG_1_MsvcSret8ByteStr_Pack Make_REG_1_MsvcSret8ByteStr() { FREG_1_MsvcSret8ByteStr_Pack P; return P; }
bool Run_REG_1_MsvcSret8ByteStr_Repro()
{
	FREG_1_MsvcSret8ByteStr_Pack P = Make_REG_1_MsvcSret8ByteStr();
	return P.A == 1 && P.B == 2 && P.C == 3;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for MsvcSret8ByteStructReturn.
 * @topic Regression
 */
bool Run_REG_1_MsvcSret8ByteStr_Guard()
{
	TArray<int32> Items;
	Items.Add(1);
	Items.Add(2);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
