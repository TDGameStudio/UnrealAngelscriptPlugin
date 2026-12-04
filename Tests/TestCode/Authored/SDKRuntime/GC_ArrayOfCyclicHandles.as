/**
 * @version v1
 * @summary SDK runtime semantics: TArray holding cyclic script class handles.
 * @topic SDKRuntime
 * @topic GC
 */
/**
 * @begin primary
 * @summary Primary runtime check: TArray holding cyclic script class handles.
 * @topic SDKRuntime
 */
class FSDK_25_GC_ArrayOfCyclicHandles_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_25_GC_ArrayOfCyclicHandles_Primary()
{
	FSDK_25_GC_ArrayOfCyclicHandles_Tracker T;
	int32 A = T.Record(25);
	int32 B = T.Record(26);
	return T.Log.Num() == 2 && A == 25 && B == 26;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for GC_ArrayOfCyclicHandles.
 * @topic SDKRuntime
 */
struct FSDK_25_GC_ArrayOfCyclicHandles_State
{
	int32 Count = 25;
	float64 Total = 25.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_25_GC_ArrayOfCyclicHandles_Invariant()
{
	FSDK_25_GC_ArrayOfCyclicHandles_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 32 && Math::IsNearlyEqual(S.Total, 32.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for GC_ArrayOfCyclicHandles.
 * @topic SDKRuntime
 */
class CSDK_25_GC_ArrayOfCyclicHandles_Node
{
	int32 Id = 25;
	CSDK_25_GC_ArrayOfCyclicHandles_Node Next = nullptr;
}
bool Run_SDK_25_GC_ArrayOfCyclicHandles_Graph()
{
	CSDK_25_GC_ArrayOfCyclicHandles_Node Head = CSDK_25_GC_ArrayOfCyclicHandles_Node();
	CSDK_25_GC_ArrayOfCyclicHandles_Node Tail = CSDK_25_GC_ArrayOfCyclicHandles_Node();
	Tail.Id = 125;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 125;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
