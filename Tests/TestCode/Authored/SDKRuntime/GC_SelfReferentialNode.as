/**
 * @version v1
 * @summary SDK runtime semantics: Self-referential handle member.
 * @topic SDKRuntime
 * @topic GC
 */
/**
 * @begin primary
 * @summary Primary runtime check: Self-referential handle member.
 * @topic SDKRuntime
 */
class FSDK_23_GC_SelfReferentialNode_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_23_GC_SelfReferentialNode_Primary()
{
	FSDK_23_GC_SelfReferentialNode_Tracker T;
	int32 A = T.Record(23);
	int32 B = T.Record(24);
	return T.Log.Num() == 2 && A == 23 && B == 24;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for GC_SelfReferentialNode.
 * @topic SDKRuntime
 */
struct FSDK_23_GC_SelfReferentialNode_State
{
	int32 Count = 23;
	float64 Total = 23.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_23_GC_SelfReferentialNode_Invariant()
{
	FSDK_23_GC_SelfReferentialNode_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 30 && Math::IsNearlyEqual(S.Total, 30.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for GC_SelfReferentialNode.
 * @topic SDKRuntime
 */
class CSDK_23_GC_SelfReferentialNode_Node
{
	int32 Id = 23;
	CSDK_23_GC_SelfReferentialNode_Node Next = nullptr;
}
bool Run_SDK_23_GC_SelfReferentialNode_Graph()
{
	CSDK_23_GC_SelfReferentialNode_Node Head = CSDK_23_GC_SelfReferentialNode_Node();
	CSDK_23_GC_SelfReferentialNode_Node Tail = CSDK_23_GC_SelfReferentialNode_Node();
	Tail.Id = 123;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 123;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
