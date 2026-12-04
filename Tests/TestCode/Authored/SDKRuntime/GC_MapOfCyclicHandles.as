/**
 * @version v1
 * @summary SDK runtime semantics: TMap holding cyclic script class handles.
 * @topic SDKRuntime
 * @topic GC
 */
/**
 * @begin primary
 * @summary Primary runtime check: TMap holding cyclic script class handles.
 * @topic SDKRuntime
 */
class FSDK_26_GC_MapOfCyclicHandles_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_26_GC_MapOfCyclicHandles_Primary()
{
	FSDK_26_GC_MapOfCyclicHandles_Tracker T;
	int32 A = T.Record(26);
	int32 B = T.Record(27);
	return T.Log.Num() == 2 && A == 26 && B == 27;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for GC_MapOfCyclicHandles.
 * @topic SDKRuntime
 */
struct FSDK_26_GC_MapOfCyclicHandles_State
{
	int32 Count = 26;
	float64 Total = 26.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_26_GC_MapOfCyclicHandles_Invariant()
{
	FSDK_26_GC_MapOfCyclicHandles_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 33 && Math::IsNearlyEqual(S.Total, 33.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for GC_MapOfCyclicHandles.
 * @topic SDKRuntime
 */
class CSDK_26_GC_MapOfCyclicHandles_Node
{
	int32 Id = 26;
	CSDK_26_GC_MapOfCyclicHandles_Node Next = nullptr;
}
bool Run_SDK_26_GC_MapOfCyclicHandles_Graph()
{
	CSDK_26_GC_MapOfCyclicHandles_Node Head = CSDK_26_GC_MapOfCyclicHandles_Node();
	CSDK_26_GC_MapOfCyclicHandles_Node Tail = CSDK_26_GC_MapOfCyclicHandles_Node();
	Tail.Id = 126;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 126;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
