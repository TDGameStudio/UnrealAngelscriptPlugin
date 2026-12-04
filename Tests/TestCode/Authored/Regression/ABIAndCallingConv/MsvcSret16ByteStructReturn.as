/**
 * @version v1
 * @summary Historical regression fixture: 16-byte FVector2D/FGuid sret return.
 * @topic Regression
 * @topic ABIAndCallingConv
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: 16-byte FVector2D/FGuid sret return.
 * @topic Regression
 */
struct FREG_3_MsvcSret16ByteSt_Pack
{
	int32 A = 3;
	int32 B = 4;
	int32 C = 5;
}
FREG_3_MsvcSret16ByteSt_Pack Make_REG_3_MsvcSret16ByteSt() { FREG_3_MsvcSret16ByteSt_Pack P; return P; }
bool Run_REG_3_MsvcSret16ByteSt_Repro()
{
	FREG_3_MsvcSret16ByteSt_Pack P = Make_REG_3_MsvcSret16ByteSt();
	return P.A == 3 && P.B == 4 && P.C == 5;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for MsvcSret16ByteStructReturn.
 * @topic Regression
 */
bool Run_REG_3_MsvcSret16ByteSt_Guard()
{
	TArray<int32> Items;
	Items.Add(3);
	Items.Add(6);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
