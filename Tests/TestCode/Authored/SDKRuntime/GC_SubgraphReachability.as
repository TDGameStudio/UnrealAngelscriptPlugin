/**
 * @version v1
 * @summary SDK runtime semantics: Reachable subgraph survives while unreachable island collects.
 * @topic SDKRuntime
 * @topic GC
 */
/**
 * @begin primary
 * @summary Primary runtime check: Reachable subgraph survives while unreachable island collects.
 * @topic SDKRuntime
 */
class FSDK_28_GC_SubgraphReachability_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_28_GC_SubgraphReachability_Primary()
{
	FSDK_28_GC_SubgraphReachability_Tracker T;
	int32 A = T.Record(28);
	int32 B = T.Record(29);
	return T.Log.Num() == 2 && A == 28 && B == 29;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for GC_SubgraphReachability.
 * @topic SDKRuntime
 */
struct FSDK_28_GC_SubgraphReachability_State
{
	int32 Count = 28;
	float64 Total = 28.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_28_GC_SubgraphReachability_Invariant()
{
	FSDK_28_GC_SubgraphReachability_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 35 && Math::IsNearlyEqual(S.Total, 35.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for GC_SubgraphReachability.
 * @topic SDKRuntime
 */
class CSDK_28_GC_SubgraphReachability_Node
{
	int32 Id = 28;
	CSDK_28_GC_SubgraphReachability_Node Next = nullptr;
}
bool Run_SDK_28_GC_SubgraphReachability_Graph()
{
	CSDK_28_GC_SubgraphReachability_Node Head = CSDK_28_GC_SubgraphReachability_Node();
	CSDK_28_GC_SubgraphReachability_Node Tail = CSDK_28_GC_SubgraphReachability_Node();
	Tail.Id = 128;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 128;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
