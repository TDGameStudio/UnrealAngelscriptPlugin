/**
 * @version v1
 * @summary Historical regression fixture: Inspecting local struct before scope exit.
 * @topic Regression
 * @topic DebuggerAndLifetimes
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: Inspecting local struct before scope exit.
 * @topic Regression
 */
struct FREG_42_DebuggerTempLife_Pack
{
	int32 A = 42;
	int32 B = 43;
	int32 C = 44;
}
FREG_42_DebuggerTempLife_Pack Make_REG_42_DebuggerTempLife() { FREG_42_DebuggerTempLife_Pack P; return P; }
bool Run_REG_42_DebuggerTempLife_Repro()
{
	FREG_42_DebuggerTempLife_Pack P = Make_REG_42_DebuggerTempLife();
	return P.A == 42 && P.B == 43 && P.C == 44;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for DebuggerTempLifetimeInspection.
 * @topic Regression
 */
bool Run_REG_42_DebuggerTempLife_Guard()
{
	TArray<int32> Items;
	Items.Add(42);
	Items.Add(84);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
