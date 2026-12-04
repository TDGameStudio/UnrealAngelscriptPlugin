/**
 * @version v1
 * @summary Historical regression fixture: access: block interaction with UPROPERTY.
 * @topic Regression
 * @topic FrontendLowering
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: access: block interaction with UPROPERTY.
 * @topic Regression
 */
struct FREG_34_AccessSpecifierB_Pack
{
	int32 A = 34;
	int32 B = 35;
	int32 C = 36;
}
FREG_34_AccessSpecifierB_Pack Make_REG_34_AccessSpecifierB() { FREG_34_AccessSpecifierB_Pack P; return P; }
bool Run_REG_34_AccessSpecifierB_Repro()
{
	FREG_34_AccessSpecifierB_Pack P = Make_REG_34_AccessSpecifierB();
	return P.A == 34 && P.B == 35 && P.C == 36;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for AccessSpecifierBeforeUProperty.
 * @topic Regression
 */
bool Run_REG_34_AccessSpecifierB_Guard()
{
	TArray<int32> Items;
	Items.Add(34);
	Items.Add(68);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
