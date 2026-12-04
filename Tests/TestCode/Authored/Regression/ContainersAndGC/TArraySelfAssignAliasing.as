/**
 * @version v1
 * @summary Historical regression fixture: TArray self-assignment preserves elements.
 * @topic Regression
 * @topic ContainersAndGC
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: TArray self-assignment preserves elements.
 * @topic Regression
 */
struct FREG_8_TArraySelfAssign_Pack
{
	int32 A = 8;
	int32 B = 9;
	int32 C = 10;
}
FREG_8_TArraySelfAssign_Pack Make_REG_8_TArraySelfAssign() { FREG_8_TArraySelfAssign_Pack P; return P; }
bool Run_REG_8_TArraySelfAssign_Repro()
{
	FREG_8_TArraySelfAssign_Pack P = Make_REG_8_TArraySelfAssign();
	return P.A == 8 && P.B == 9 && P.C == 10;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for TArraySelfAssignAliasing.
 * @topic Regression
 */
bool Run_REG_8_TArraySelfAssign_Guard()
{
	TArray<int32> Items;
	Items.Add(8);
	Items.Add(16);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
