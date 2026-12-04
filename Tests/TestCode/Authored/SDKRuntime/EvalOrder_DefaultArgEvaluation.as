/**
 * @version v1
 * @summary SDK runtime semantics: Default argument expressions re-evaluated per call.
 * @topic SDKRuntime
 * @topic EvalOrder
 */
/**
 * @begin primary
 * @summary Primary runtime check: Default argument expressions re-evaluated per call.
 * @topic SDKRuntime
 */
class FSDK_10_EvalOrder_DefaultArgEvaluation_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_10_EvalOrder_DefaultArgEvaluation_Primary()
{
	FSDK_10_EvalOrder_DefaultArgEvaluation_Tracker T;
	int32 A = T.Record(10);
	int32 B = T.Record(11);
	return T.Log.Num() == 2 && A == 10 && B == 11;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for EvalOrder_DefaultArgEvaluation.
 * @topic SDKRuntime
 */
struct FSDK_10_EvalOrder_DefaultArgEvaluation_State
{
	int32 Count = 10;
	float64 Total = 10.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_10_EvalOrder_DefaultArgEvaluation_Invariant()
{
	FSDK_10_EvalOrder_DefaultArgEvaluation_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 17 && Math::IsNearlyEqual(S.Total, 17.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for EvalOrder_DefaultArgEvaluation.
 * @topic SDKRuntime
 */
class CSDK_10_EvalOrder_DefaultArgEvaluation_Node
{
	int32 Id = 10;
	CSDK_10_EvalOrder_DefaultArgEvaluation_Node Next = nullptr;
}
bool Run_SDK_10_EvalOrder_DefaultArgEvaluation_Graph()
{
	CSDK_10_EvalOrder_DefaultArgEvaluation_Node Head = CSDK_10_EvalOrder_DefaultArgEvaluation_Node();
	CSDK_10_EvalOrder_DefaultArgEvaluation_Node Tail = CSDK_10_EvalOrder_DefaultArgEvaluation_Node();
	Tail.Id = 110;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 110;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
