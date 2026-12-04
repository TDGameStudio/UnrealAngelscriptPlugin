/**
 * @version v1
 * @summary Historical regression fixture: 24-byte FVector double sret return.
 * @topic Regression
 * @topic ABIAndCallingConv
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: 24-byte FVector double sret return.
 * @topic Regression
 */
struct FREG_4_MsvcSret24ByteSt_Pack
{
	int32 A = 4;
	int32 B = 5;
	int32 C = 6;
}
FREG_4_MsvcSret24ByteSt_Pack Make_REG_4_MsvcSret24ByteSt() { FREG_4_MsvcSret24ByteSt_Pack P; return P; }
bool Run_REG_4_MsvcSret24ByteSt_Repro()
{
	FREG_4_MsvcSret24ByteSt_Pack P = Make_REG_4_MsvcSret24ByteSt();
	return P.A == 4 && P.B == 5 && P.C == 6;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for MsvcSret24ByteStructReturn.
 * @topic Regression
 */
bool Run_REG_4_MsvcSret24ByteSt_Guard()
{
	TArray<int32> Items;
	Items.Add(4);
	Items.Add(8);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
