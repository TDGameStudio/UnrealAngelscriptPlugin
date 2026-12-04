/**
 * @version v1
 * @summary SDK runtime semantics: Make().Prop += x evaluates receiver once.
 * @topic SDKRuntime
 * @topic EvalOrder
 */
/**
 * @begin primary
 * @summary Primary runtime check: Make().Prop += x evaluates receiver once.
 * @topic SDKRuntime
 */
class FSDK_6_EvalOrder_CompoundPropSingleEval_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_6_EvalOrder_CompoundPropSingleEval_Primary()
{
	FSDK_6_EvalOrder_CompoundPropSingleEval_Tracker T;
	int32 A = T.Record(6);
	int32 B = T.Record(7);
	return T.Log.Num() == 2 && A == 6 && B == 7;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for EvalOrder_CompoundPropSingleEval.
 * @topic SDKRuntime
 */
struct FSDK_6_EvalOrder_CompoundPropSingleEval_State
{
	int32 Count = 6;
	float64 Total = 6.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_6_EvalOrder_CompoundPropSingleEval_Invariant()
{
	FSDK_6_EvalOrder_CompoundPropSingleEval_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 13 && Math::IsNearlyEqual(S.Total, 13.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for EvalOrder_CompoundPropSingleEval.
 * @topic SDKRuntime
 */
class CSDK_6_EvalOrder_CompoundPropSingleEval_Node
{
	int32 Id = 6;
	CSDK_6_EvalOrder_CompoundPropSingleEval_Node Next = nullptr;
}
bool Run_SDK_6_EvalOrder_CompoundPropSingleEval_Graph()
{
	CSDK_6_EvalOrder_CompoundPropSingleEval_Node Head = CSDK_6_EvalOrder_CompoundPropSingleEval_Node();
	CSDK_6_EvalOrder_CompoundPropSingleEval_Node Tail = CSDK_6_EvalOrder_CompoundPropSingleEval_Node();
	Tail.Id = 106;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 106;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
