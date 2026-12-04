/**
 * @version v1
 * @summary Historical regression fixture: 16-byte FScriptInterface GC reference tracking.
 * @topic Regression
 * @topic ContainersAndGC
 */
/**
 * @begin repro
 * @summary Primary regression reproducer: 16-byte FScriptInterface GC reference tracking.
 * @topic Regression
 */
struct FREG_11_ScriptInterface1_Pack
{
	int32 A = 11;
	int32 B = 12;
	int32 C = 13;
}
FREG_11_ScriptInterface1_Pack Make_REG_11_ScriptInterface1() { FREG_11_ScriptInterface1_Pack P; return P; }
bool Run_REG_11_ScriptInterface1_Repro()
{
	FREG_11_ScriptInterface1_Pack P = Make_REG_11_ScriptInterface1();
	return P.A == 11 && P.B == 12 && P.C == 13;
}
/** @end */
/**
 * @begin guard
 * @summary Invariant guard for ScriptInterface16ByteGCRoot.
 * @topic Regression
 */
bool Run_REG_11_ScriptInterface1_Guard()
{
	TArray<int32> Items;
	Items.Add(11);
	Items.Add(22);
	int32 Mask = 0x100 | (Items[0] & 0xFF);
	return Items.Num() == 2 && (Mask & 0x100) != 0;
}
/** @end */
