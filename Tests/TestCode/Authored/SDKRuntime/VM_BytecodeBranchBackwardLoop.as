/**
 * @version v1
 * @summary SDK runtime semantics: Backward branch loop with accumulator invariant.
 * @topic SDKRuntime
 * @topic VM
 */
/**
 * @begin primary
 * @summary Primary runtime check: Backward branch loop with accumulator invariant.
 * @topic SDKRuntime
 */
class FSDK_36_VM_BytecodeBranchBackwardLoop_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_36_VM_BytecodeBranchBackwardLoop_Primary()
{
	FSDK_36_VM_BytecodeBranchBackwardLoop_Tracker T;
	int32 A = T.Record(36);
	int32 B = T.Record(37);
	return T.Log.Num() == 2 && A == 36 && B == 37;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for VM_BytecodeBranchBackwardLoop.
 * @topic SDKRuntime
 */
struct FSDK_36_VM_BytecodeBranchBackwardLoop_State
{
	int32 Count = 36;
	float64 Total = 36.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_36_VM_BytecodeBranchBackwardLoop_Invariant()
{
	FSDK_36_VM_BytecodeBranchBackwardLoop_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 43 && Math::IsNearlyEqual(S.Total, 43.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for VM_BytecodeBranchBackwardLoop.
 * @topic SDKRuntime
 */
class CSDK_36_VM_BytecodeBranchBackwardLoop_Node
{
	int32 Id = 36;
	CSDK_36_VM_BytecodeBranchBackwardLoop_Node Next = nullptr;
}
bool Run_SDK_36_VM_BytecodeBranchBackwardLoop_Graph()
{
	CSDK_36_VM_BytecodeBranchBackwardLoop_Node Head = CSDK_36_VM_BytecodeBranchBackwardLoop_Node();
	CSDK_36_VM_BytecodeBranchBackwardLoop_Node Tail = CSDK_36_VM_BytecodeBranchBackwardLoop_Node();
	Tail.Id = 136;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 136;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
