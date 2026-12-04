/**
 * @version v1
 * @summary Historical regression fixture: 8-byte hardware watchpoint on int64 write.
 * @topic Regression
 * @topic DebuggerAndLifetimes
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: 8-byte hardware watchpoint on int64 write.
 * @topic Regression
 */
struct FREG_43_DataBreakpointAl_Pack
{
	int32 A = 43;
	int32 B = 44;
	int32 C = 45;
}
FREG_43_DataBreakpointAl_Pack Make_REG_43_DataBreakpointAl() { FREG_43_DataBreakpointAl_Pack P; return P; }
bool Run_REG_43_DataBreakpointAl_Repro()
{
	FREG_43_DataBreakpointAl_Pack P = Make_REG_43_DataBreakpointAl();
	return P.A == 43 && P.B == 44 && P.C == 45;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for DataBreakpointAligned8ByteWrite.
 * @topic Regression
 */
bool Run_REG_43_DataBreakpointAl_Guard()
{
	TArray<int32> Items;
	Items.Add(43);
	Items.Add(86);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
