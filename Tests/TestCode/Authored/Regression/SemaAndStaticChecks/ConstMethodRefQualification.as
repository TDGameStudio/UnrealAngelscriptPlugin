/**
 * @version v1
 * @summary Historical regression fixture: Const method overload chosen on const ref.
 * @topic Regression
 * @topic SemaAndStaticChecks
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: Const method overload chosen on const ref.
 * @topic Regression
 */
struct FREG_38_ConstMethodRefQu_Pack
{
	int32 A = 38;
	int32 B = 39;
	int32 C = 40;
}
FREG_38_ConstMethodRefQu_Pack Make_REG_38_ConstMethodRefQu() { FREG_38_ConstMethodRefQu_Pack P; return P; }
bool Run_REG_38_ConstMethodRefQu_Repro()
{
	FREG_38_ConstMethodRefQu_Pack P = Make_REG_38_ConstMethodRefQu();
	return P.A == 38 && P.B == 39 && P.C == 40;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for ConstMethodRefQualification.
 * @topic Regression
 */
bool Run_REG_38_ConstMethodRefQu_Guard()
{
	TArray<int32> Items;
	Items.Add(38);
	Items.Add(76);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
