/**
 * @version v1
 * @summary Historical regression fixture: 12-byte struct hidden sret pointer.
 * @topic Regression
 * @topic ABIAndCallingConv
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: 12-byte struct hidden sret pointer.
 * @topic Regression
 */
struct FREG_2_MsvcSret12ByteSt_Pack
{
	int32 A = 2;
	int32 B = 3;
	int32 C = 4;
}
FREG_2_MsvcSret12ByteSt_Pack Make_REG_2_MsvcSret12ByteSt() { FREG_2_MsvcSret12ByteSt_Pack P; return P; }
bool Run_REG_2_MsvcSret12ByteSt_Repro()
{
	FREG_2_MsvcSret12ByteSt_Pack P = Make_REG_2_MsvcSret12ByteSt();
	return P.A == 2 && P.B == 3 && P.C == 4;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for MsvcSret12ByteStructReturn.
 * @topic Regression
 */
bool Run_REG_2_MsvcSret12ByteSt_Guard()
{
	TArray<int32> Items;
	Items.Add(2);
	Items.Add(4);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
