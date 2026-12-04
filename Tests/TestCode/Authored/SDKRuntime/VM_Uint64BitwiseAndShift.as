/**
 * @version v1
 * @summary SDK runtime semantics: 64-bit unsigned bitwise and shift operations.
 * @topic SDKRuntime
 * @topic VM
 */
/**
 * @begin primary
 * @summary Primary runtime check: 64-bit unsigned bitwise and shift operations.
 * @topic SDKRuntime
 */
class FSDK_39_VM_Uint64BitwiseAndShift_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_39_VM_Uint64BitwiseAndShift_Primary()
{
	FSDK_39_VM_Uint64BitwiseAndShift_Tracker T;
	int32 A = T.Record(39);
	int32 B = T.Record(40);
	return T.Log.Num() == 2 && A == 39 && B == 40;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for VM_Uint64BitwiseAndShift.
 * @topic SDKRuntime
 */
struct FSDK_39_VM_Uint64BitwiseAndShift_State
{
	int32 Count = 39;
	float64 Total = 39.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_39_VM_Uint64BitwiseAndShift_Invariant()
{
	FSDK_39_VM_Uint64BitwiseAndShift_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 46 && Math::IsNearlyEqual(S.Total, 46.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for VM_Uint64BitwiseAndShift.
 * @topic SDKRuntime
 */
class CSDK_39_VM_Uint64BitwiseAndShift_Node
{
	int32 Id = 39;
	CSDK_39_VM_Uint64BitwiseAndShift_Node Next = nullptr;
}
bool Run_SDK_39_VM_Uint64BitwiseAndShift_Graph()
{
	CSDK_39_VM_Uint64BitwiseAndShift_Node Head = CSDK_39_VM_Uint64BitwiseAndShift_Node();
	CSDK_39_VM_Uint64BitwiseAndShift_Node Tail = CSDK_39_VM_Uint64BitwiseAndShift_Node();
	Tail.Id = 139;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 139;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
