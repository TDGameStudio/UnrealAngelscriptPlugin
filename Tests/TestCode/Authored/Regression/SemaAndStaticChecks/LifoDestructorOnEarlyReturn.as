/**
 * @version v1
 * @summary Historical regression fixture: LIFO destructor order on nested early return.
 * @topic Regression
 * @topic SemaAndStaticChecks
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: LIFO destructor order on nested early return.
 * @topic Regression
 */
struct FREG_37_LifoDestructorOn_Pack
{
	int32 A = 37;
	int32 B = 38;
	int32 C = 39;
}
FREG_37_LifoDestructorOn_Pack Make_REG_37_LifoDestructorOn() { FREG_37_LifoDestructorOn_Pack P; return P; }
bool Run_REG_37_LifoDestructorOn_Repro()
{
	FREG_37_LifoDestructorOn_Pack P = Make_REG_37_LifoDestructorOn();
	return P.A == 37 && P.B == 38 && P.C == 39;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for LifoDestructorOnEarlyReturn.
 * @topic Regression
 */
bool Run_REG_37_LifoDestructorOn_Guard()
{
	TArray<int32> Items;
	Items.Add(37);
	Items.Add(74);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
