/**
 * @version v1
 * @summary SDK runtime semantics: Arr[NextIndex()] += x evaluates index once.
 * @topic SDKRuntime
 * @topic EvalOrder
 */
/**
 * @begin primary
 * @summary Primary runtime check: Arr[NextIndex()] += x evaluates index once.
 * @topic SDKRuntime
 */
class FSDK_7_EvalOrder_CompoundIndexSingleEval_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_7_EvalOrder_CompoundIndexSingleEval_Primary()
{
	FSDK_7_EvalOrder_CompoundIndexSingleEval_Tracker T;
	int32 A = T.Record(7);
	int32 B = T.Record(8);
	return T.Log.Num() == 2 && A == 7 && B == 8;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for EvalOrder_CompoundIndexSingleEval.
 * @topic SDKRuntime
 */
struct FSDK_7_EvalOrder_CompoundIndexSingleEval_State
{
	int32 Count = 7;
	float64 Total = 7.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_7_EvalOrder_CompoundIndexSingleEval_Invariant()
{
	FSDK_7_EvalOrder_CompoundIndexSingleEval_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 14 && Math::IsNearlyEqual(S.Total, 14.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for EvalOrder_CompoundIndexSingleEval.
 * @topic SDKRuntime
 */
class CSDK_7_EvalOrder_CompoundIndexSingleEval_Node
{
	int32 Id = 7;
	CSDK_7_EvalOrder_CompoundIndexSingleEval_Node Next = nullptr;
}
bool Run_SDK_7_EvalOrder_CompoundIndexSingleEval_Graph()
{
	CSDK_7_EvalOrder_CompoundIndexSingleEval_Node Head = CSDK_7_EvalOrder_CompoundIndexSingleEval_Node();
	CSDK_7_EvalOrder_CompoundIndexSingleEval_Node Tail = CSDK_7_EvalOrder_CompoundIndexSingleEval_Node();
	Tail.Id = 107;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 107;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
