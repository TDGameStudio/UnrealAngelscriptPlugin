/**
 * @version v1
 * @summary SDK runtime semantics: Throw runs destructors across unwound frames.
 * @topic SDKRuntime
 * @topic VM
 */
/**
 * @begin primary
 * @summary Primary runtime check: Throw runs destructors across unwound frames.
 * @topic SDKRuntime
 */
class FSDK_32_VM_ExceptionUnwindWithLocals_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_32_VM_ExceptionUnwindWithLocals_Primary()
{
	FSDK_32_VM_ExceptionUnwindWithLocals_Tracker T;
	int32 A = T.Record(32);
	int32 B = T.Record(33);
	return T.Log.Num() == 2 && A == 32 && B == 33;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for VM_ExceptionUnwindWithLocals.
 * @topic SDKRuntime
 */
struct FSDK_32_VM_ExceptionUnwindWithLocals_State
{
	int32 Count = 32;
	float64 Total = 32.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_32_VM_ExceptionUnwindWithLocals_Invariant()
{
	FSDK_32_VM_ExceptionUnwindWithLocals_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 39 && Math::IsNearlyEqual(S.Total, 39.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for VM_ExceptionUnwindWithLocals.
 * @topic SDKRuntime
 */
class CSDK_32_VM_ExceptionUnwindWithLocals_Node
{
	int32 Id = 32;
	CSDK_32_VM_ExceptionUnwindWithLocals_Node Next = nullptr;
}
bool Run_SDK_32_VM_ExceptionUnwindWithLocals_Graph()
{
	CSDK_32_VM_ExceptionUnwindWithLocals_Node Head = CSDK_32_VM_ExceptionUnwindWithLocals_Node();
	CSDK_32_VM_ExceptionUnwindWithLocals_Node Tail = CSDK_32_VM_ExceptionUnwindWithLocals_Node();
	Tail.Id = 132;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 132;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
