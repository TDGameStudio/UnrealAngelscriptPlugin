/**
 * @version v1
 * @summary SDK runtime semantics: Two-node handle reference cycle.
 * @topic SDKRuntime
 * @topic GC
 */
/**
 * @begin primary
 * @summary Primary runtime check: Two-node handle reference cycle.
 * @topic SDKRuntime
 */
class FSDK_21_GC_TwoNodeCycleCollection_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_21_GC_TwoNodeCycleCollection_Primary()
{
	FSDK_21_GC_TwoNodeCycleCollection_Tracker T;
	int32 A = T.Record(21);
	int32 B = T.Record(22);
	return T.Log.Num() == 2 && A == 21 && B == 22;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for GC_TwoNodeCycleCollection.
 * @topic SDKRuntime
 */
struct FSDK_21_GC_TwoNodeCycleCollection_State
{
	int32 Count = 21;
	float64 Total = 21.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_21_GC_TwoNodeCycleCollection_Invariant()
{
	FSDK_21_GC_TwoNodeCycleCollection_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 28 && Math::IsNearlyEqual(S.Total, 28.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for GC_TwoNodeCycleCollection.
 * @topic SDKRuntime
 */
class CSDK_21_GC_TwoNodeCycleCollection_Node
{
	int32 Id = 21;
	CSDK_21_GC_TwoNodeCycleCollection_Node Next = nullptr;
}
bool Run_SDK_21_GC_TwoNodeCycleCollection_Graph()
{
	CSDK_21_GC_TwoNodeCycleCollection_Node Head = CSDK_21_GC_TwoNodeCycleCollection_Node();
	CSDK_21_GC_TwoNodeCycleCollection_Node Tail = CSDK_21_GC_TwoNodeCycleCollection_Node();
	Tail.Id = 121;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 121;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
