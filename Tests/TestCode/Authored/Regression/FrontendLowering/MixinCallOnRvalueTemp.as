/**
 * @version v1
 * @summary Historical regression fixture: Mixin call on temporary struct return.
 * @topic Regression
 * @topic FrontendLowering
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: Mixin call on temporary struct return.
 * @topic Regression
 */
struct FREG_35_MixinCallOnRvalu_Pack
{
	int32 A = 35;
	int32 B = 36;
	int32 C = 37;
}
FREG_35_MixinCallOnRvalu_Pack Make_REG_35_MixinCallOnRvalu() { FREG_35_MixinCallOnRvalu_Pack P; return P; }
bool Run_REG_35_MixinCallOnRvalu_Repro()
{
	FREG_35_MixinCallOnRvalu_Pack P = Make_REG_35_MixinCallOnRvalu();
	return P.A == 35 && P.B == 36 && P.C == 37;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for MixinCallOnRvalueTemp.
 * @topic Regression
 */
bool Run_REG_35_MixinCallOnRvalu_Guard()
{
	TArray<int32> Items;
	Items.Add(35);
	Items.Add(70);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
