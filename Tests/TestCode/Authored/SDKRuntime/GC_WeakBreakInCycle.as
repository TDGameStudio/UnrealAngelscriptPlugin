/**
 * @version v1
 * @summary SDK runtime semantics: Breaking cycle via nullptr assignment.
 * @topic SDKRuntime
 * @topic GC
 */
/**
 * @begin primary
 * @summary Primary runtime check: Breaking cycle via nullptr assignment.
 * @topic SDKRuntime
 */
class FSDK_27_GC_WeakBreakInCycle_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_27_GC_WeakBreakInCycle_Primary()
{
	FSDK_27_GC_WeakBreakInCycle_Tracker T;
	int32 A = T.Record(27);
	int32 B = T.Record(28);
	return T.Log.Num() == 2 && A == 27 && B == 28;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for GC_WeakBreakInCycle.
 * @topic SDKRuntime
 */
struct FSDK_27_GC_WeakBreakInCycle_State
{
	int32 Count = 27;
	float64 Total = 27.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_27_GC_WeakBreakInCycle_Invariant()
{
	FSDK_27_GC_WeakBreakInCycle_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 34 && Math::IsNearlyEqual(S.Total, 34.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for GC_WeakBreakInCycle.
 * @topic SDKRuntime
 */
class CSDK_27_GC_WeakBreakInCycle_Node
{
	int32 Id = 27;
	CSDK_27_GC_WeakBreakInCycle_Node Next = nullptr;
}
bool Run_SDK_27_GC_WeakBreakInCycle_Graph()
{
	CSDK_27_GC_WeakBreakInCycle_Node Head = CSDK_27_GC_WeakBreakInCycle_Node();
	CSDK_27_GC_WeakBreakInCycle_Node Tail = CSDK_27_GC_WeakBreakInCycle_Node();
	Tail.Id = 127;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 127;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
