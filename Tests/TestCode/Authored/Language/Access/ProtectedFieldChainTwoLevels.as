/**
 * @version v1
 * @summary Core language coverage for Access ProtectedFieldChainTwoLevels (int32 DeepVal = 77;).
 * @topic Language
 * @topic Access
 *
 * nominal // Nominal ProtectedFieldChainTwoLevels execution path.
 * boundary // Boundary reference parameter path for ProtectedFieldChainTwoLevels.
 * hierarchy // Class hierarchy interaction for ProtectedFieldChainTwoLevels.
 * loop-accum // Control-flow loop accumulation for ProtectedFieldChainTwoLevels.
 */
/**
 * @begin nominal
 * @summary Nominal ProtectedFieldChainTwoLevels execution path.
 * @topic Language
 */
struct FT1_Access_ProtectedFieldChainTwoLevels_10_Data
{
	int32 Base = 10;
	int32 Accum(int32 Delta) const { return Base + Delta; }
}
int32 Run_T1_Access_ProtectedFieldChainTwoLevels_10_Nominal()
{
	FT1_Access_ProtectedFieldChainTwoLevels_10_Data D;
	int32 Sum = D.Accum(20);
	return Sum == 30 ? 1 : 0;
}
/** @end */
/**
 * @begin boundary
 * @summary Boundary reference parameter path for ProtectedFieldChainTwoLevels.
 * @topic Language
 */
int32 Helper_T1_Access_ProtectedFieldChainTwoLevels_10_Boundary(const int32&in Input, int32&out Result)
{
	Result = Input * 2 + 10;
	return Result - Input;
}
bool Run_T1_Access_ProtectedFieldChainTwoLevels_10_Boundary()
{
	int32 OutVal = 0;
	int32 Diff = Helper_T1_Access_ProtectedFieldChainTwoLevels_10_Boundary(15, OutVal);
	return OutVal == 40 && Diff == 25;
}
/** @end */
/**
 * @begin hierarchy
 * @summary Class hierarchy interaction for ProtectedFieldChainTwoLevels.
 * @topic Language
 */
class CT1_Access_ProtectedFieldChainTwoLevels_10_Base
{
	int32 Tag = 10;
	int32 Eval(int32 X) const { return Tag + X; }
}
class CT1_Access_ProtectedFieldChainTwoLevels_10_Derived : CT1_Access_ProtectedFieldChainTwoLevels_10_Base
{
	int32 Eval(int32 X) const override { return CT1_Access_ProtectedFieldChainTwoLevels_10_Base::Eval(X) * 2; }
}
bool Run_T1_Access_ProtectedFieldChainTwoLevels_10_Hierarchy()
{
	CT1_Access_ProtectedFieldChainTwoLevels_10_Base@ Obj = CT1_Access_ProtectedFieldChainTwoLevels_10_Derived();
	return Obj.Eval(4) == 28;
}
/** @end */
/**
 * @begin loop-accum
 * @summary Control-flow loop accumulation for ProtectedFieldChainTwoLevels.
 * @topic Language
 */
int32 Run_T1_Access_ProtectedFieldChainTwoLevels_10_LoopAccum()
{
	int32 Acc = 10;
	for (int32 I = 1; I <= 4; ++I)
	{
		if (I == 3) continue;
		Acc += I;
	}
	return Acc == 17 ? Acc : -1;
}
/** @end */
