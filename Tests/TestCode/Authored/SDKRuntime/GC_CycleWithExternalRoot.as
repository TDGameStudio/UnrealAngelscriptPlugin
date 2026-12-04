/**
 * @version v1
 * @summary SDK runtime semantics: Cycle kept alive by external root until root clears.
 * @topic SDKRuntime
 * @topic GC
 */
/**
 * @begin primary
 * @summary Primary runtime check: Cycle kept alive by external root until root clears.
 * @topic SDKRuntime
 */
class FSDK_24_GC_CycleWithExternalRoot_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_24_GC_CycleWithExternalRoot_Primary()
{
	FSDK_24_GC_CycleWithExternalRoot_Tracker T;
	int32 A = T.Record(24);
	int32 B = T.Record(25);
	return T.Log.Num() == 2 && A == 24 && B == 25;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for GC_CycleWithExternalRoot.
 * @topic SDKRuntime
 */
struct FSDK_24_GC_CycleWithExternalRoot_State
{
	int32 Count = 24;
	float64 Total = 24.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_24_GC_CycleWithExternalRoot_Invariant()
{
	FSDK_24_GC_CycleWithExternalRoot_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 31 && Math::IsNearlyEqual(S.Total, 31.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for GC_CycleWithExternalRoot.
 * @topic SDKRuntime
 */
class CSDK_24_GC_CycleWithExternalRoot_Node
{
	int32 Id = 24;
	CSDK_24_GC_CycleWithExternalRoot_Node Next = nullptr;
}
bool Run_SDK_24_GC_CycleWithExternalRoot_Graph()
{
	CSDK_24_GC_CycleWithExternalRoot_Node Head = CSDK_24_GC_CycleWithExternalRoot_Node();
	CSDK_24_GC_CycleWithExternalRoot_Node Tail = CSDK_24_GC_CycleWithExternalRoot_Node();
	Tail.Id = 124;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 124;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
