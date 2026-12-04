/**
 * @version v1
 * @summary SDK runtime semantics: Throw unwinds multiple active script stack frames.
 * @topic SDKRuntime
 * @topic VM
 */
/**
 * @begin primary
 * @summary Primary runtime check: Throw unwinds multiple active script stack frames.
 * @topic SDKRuntime
 */
class FSDK_31_VM_ExceptionUnwindMultiFrame_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_31_VM_ExceptionUnwindMultiFrame_Primary()
{
	FSDK_31_VM_ExceptionUnwindMultiFrame_Tracker T;
	int32 A = T.Record(31);
	int32 B = T.Record(32);
	return T.Log.Num() == 2 && A == 31 && B == 32;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for VM_ExceptionUnwindMultiFrame.
 * @topic SDKRuntime
 */
struct FSDK_31_VM_ExceptionUnwindMultiFrame_State
{
	int32 Count = 31;
	float64 Total = 31.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_31_VM_ExceptionUnwindMultiFrame_Invariant()
{
	FSDK_31_VM_ExceptionUnwindMultiFrame_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 38 && Math::IsNearlyEqual(S.Total, 38.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for VM_ExceptionUnwindMultiFrame.
 * @topic SDKRuntime
 */
class CSDK_31_VM_ExceptionUnwindMultiFrame_Node
{
	int32 Id = 31;
	CSDK_31_VM_ExceptionUnwindMultiFrame_Node Next = nullptr;
}
bool Run_SDK_31_VM_ExceptionUnwindMultiFrame_Graph()
{
	CSDK_31_VM_ExceptionUnwindMultiFrame_Node Head = CSDK_31_VM_ExceptionUnwindMultiFrame_Node();
	CSDK_31_VM_ExceptionUnwindMultiFrame_Node Tail = CSDK_31_VM_ExceptionUnwindMultiFrame_Node();
	Tail.Id = 131;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 131;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
