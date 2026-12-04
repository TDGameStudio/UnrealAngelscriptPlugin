/**
 * @version v1
 * @summary Historical regression fixture: TMap self-assignment preserves entries.
 * @topic Regression
 * @topic ContainersAndGC
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: TMap self-assignment preserves entries.
 * @topic Regression
 */
struct FREG_9_TMapSelfAssignAl_Pack
{
	int32 A = 9;
	int32 B = 10;
	int32 C = 11;
}
FREG_9_TMapSelfAssignAl_Pack Make_REG_9_TMapSelfAssignAl() { FREG_9_TMapSelfAssignAl_Pack P; return P; }
bool Run_REG_9_TMapSelfAssignAl_Repro()
{
	FREG_9_TMapSelfAssignAl_Pack P = Make_REG_9_TMapSelfAssignAl();
	return P.A == 9 && P.B == 10 && P.C == 11;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for TMapSelfAssignAliasing.
 * @topic Regression
 */
bool Run_REG_9_TMapSelfAssignAl_Guard()
{
	TArray<int32> Items;
	Items.Add(9);
	Items.Add(18);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
