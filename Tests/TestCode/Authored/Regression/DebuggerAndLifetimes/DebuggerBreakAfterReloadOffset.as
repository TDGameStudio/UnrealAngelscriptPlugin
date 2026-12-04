/**
 * @version v1
 * @summary Historical regression fixture: Breakpoint line offset remapped after reload.
 * @topic Regression
 * @topic DebuggerAndLifetimes
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: Breakpoint line offset remapped after reload.
 * @topic Regression
 */
struct FREG_40_DebuggerBreakAft_Pack
{
	int32 A = 40;
	int32 B = 41;
	int32 C = 42;
}
FREG_40_DebuggerBreakAft_Pack Make_REG_40_DebuggerBreakAft() { FREG_40_DebuggerBreakAft_Pack P; return P; }
bool Run_REG_40_DebuggerBreakAft_Repro()
{
	FREG_40_DebuggerBreakAft_Pack P = Make_REG_40_DebuggerBreakAft();
	return P.A == 40 && P.B == 41 && P.C == 42;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for DebuggerBreakAfterReloadOffset.
 * @topic Regression
 */
bool Run_REG_40_DebuggerBreakAft_Guard()
{
	TArray<int32> Items;
	Items.Add(40);
	Items.Add(80);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
