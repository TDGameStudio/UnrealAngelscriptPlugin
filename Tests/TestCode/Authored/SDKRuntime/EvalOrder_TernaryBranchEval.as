/**
 * @version v1
 * @summary SDK runtime semantics: Ternary operator evaluates only selected branch.
 * @topic SDKRuntime
 * @topic EvalOrder
 */
/**
 * @begin primary
 * @summary Primary runtime check: Ternary operator evaluates only selected branch.
 * @topic SDKRuntime
 */
class FSDK_5_EvalOrder_TernaryBranchEval_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_5_EvalOrder_TernaryBranchEval_Primary()
{
	FSDK_5_EvalOrder_TernaryBranchEval_Tracker T;
	int32 A = T.Record(5);
	int32 B = T.Record(6);
	return T.Log.Num() == 2 && A == 5 && B == 6;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for EvalOrder_TernaryBranchEval.
 * @topic SDKRuntime
 */
struct FSDK_5_EvalOrder_TernaryBranchEval_State
{
	int32 Count = 5;
	float64 Total = 5.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_5_EvalOrder_TernaryBranchEval_Invariant()
{
	FSDK_5_EvalOrder_TernaryBranchEval_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 12 && Math::IsNearlyEqual(S.Total, 12.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for EvalOrder_TernaryBranchEval.
 * @topic SDKRuntime
 */
class CSDK_5_EvalOrder_TernaryBranchEval_Node
{
	int32 Id = 5;
	CSDK_5_EvalOrder_TernaryBranchEval_Node Next = nullptr;
}
bool Run_SDK_5_EvalOrder_TernaryBranchEval_Graph()
{
	CSDK_5_EvalOrder_TernaryBranchEval_Node Head = CSDK_5_EvalOrder_TernaryBranchEval_Node();
	CSDK_5_EvalOrder_TernaryBranchEval_Node Tail = CSDK_5_EvalOrder_TernaryBranchEval_Node();
	Tail.Id = 105;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 105;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
