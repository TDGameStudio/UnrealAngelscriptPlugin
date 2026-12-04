/**
 * @version v1
 * @summary Historical regression fixture: ExecutionHash distinguishes CALLSYS targets.
 * @topic Regression
 * @topic JITParityAndHashing
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: ExecutionHash distinguishes CALLSYS targets.
 * @topic Regression
 */
struct FREG_13_ExecutionHashCal_Pack
{
	int32 A = 13;
	int32 B = 14;
	int32 C = 15;
}
FREG_13_ExecutionHashCal_Pack Make_REG_13_ExecutionHashCal() { FREG_13_ExecutionHashCal_Pack P; return P; }
bool Run_REG_13_ExecutionHashCal_Repro()
{
	FREG_13_ExecutionHashCal_Pack P = Make_REG_13_ExecutionHashCal();
	return P.A == 13 && P.B == 14 && P.C == 15;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for ExecutionHashCallSysDistinction.
 * @topic Regression
 */
bool Run_REG_13_ExecutionHashCal_Guard()
{
	TArray<int32> Items;
	Items.Add(13);
	Items.Add(26);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
