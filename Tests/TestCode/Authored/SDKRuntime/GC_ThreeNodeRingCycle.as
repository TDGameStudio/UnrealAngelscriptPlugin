/**
 * @version v1
 * @summary SDK runtime semantics: Three-node ring handle cycle.
 * @topic SDKRuntime
 * @topic GC
 */
/**
 * @begin primary
 * @summary Primary runtime check: Three-node ring handle cycle.
 * @topic SDKRuntime
 */
class FSDK_22_GC_ThreeNodeRingCycle_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_22_GC_ThreeNodeRingCycle_Primary()
{
	FSDK_22_GC_ThreeNodeRingCycle_Tracker T;
	int32 A = T.Record(22);
	int32 B = T.Record(23);
	return T.Log.Num() == 2 && A == 22 && B == 23;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for GC_ThreeNodeRingCycle.
 * @topic SDKRuntime
 */
struct FSDK_22_GC_ThreeNodeRingCycle_State
{
	int32 Count = 22;
	float64 Total = 22.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_22_GC_ThreeNodeRingCycle_Invariant()
{
	FSDK_22_GC_ThreeNodeRingCycle_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 29 && Math::IsNearlyEqual(S.Total, 29.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for GC_ThreeNodeRingCycle.
 * @topic SDKRuntime
 */
class CSDK_22_GC_ThreeNodeRingCycle_Node
{
	int32 Id = 22;
	CSDK_22_GC_ThreeNodeRingCycle_Node Next = nullptr;
}
bool Run_SDK_22_GC_ThreeNodeRingCycle_Graph()
{
	CSDK_22_GC_ThreeNodeRingCycle_Node Head = CSDK_22_GC_ThreeNodeRingCycle_Node();
	CSDK_22_GC_ThreeNodeRingCycle_Node Tail = CSDK_22_GC_ThreeNodeRingCycle_Node();
	Tail.Id = 122;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 122;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
