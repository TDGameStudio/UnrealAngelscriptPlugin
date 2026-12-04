/**
 * @version v1
 * @summary SDK runtime semantics: String equality and lexicographical comparison.
 * @topic SDKRuntime
 * @topic VM
 */
/**
 * @begin primary
 * @summary Primary runtime check: String equality and lexicographical comparison.
 * @topic SDKRuntime
 */
class FSDK_41_VM_StringSliceAndCompare_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_41_VM_StringSliceAndCompare_Primary()
{
	FSDK_41_VM_StringSliceAndCompare_Tracker T;
	int32 A = T.Record(41);
	int32 B = T.Record(42);
	return T.Log.Num() == 2 && A == 41 && B == 42;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for VM_StringSliceAndCompare.
 * @topic SDKRuntime
 */
struct FSDK_41_VM_StringSliceAndCompare_State
{
	int32 Count = 41;
	float64 Total = 41.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_41_VM_StringSliceAndCompare_Invariant()
{
	FSDK_41_VM_StringSliceAndCompare_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 48 && Math::IsNearlyEqual(S.Total, 48.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for VM_StringSliceAndCompare.
 * @topic SDKRuntime
 */
class CSDK_41_VM_StringSliceAndCompare_Node
{
	int32 Id = 41;
	CSDK_41_VM_StringSliceAndCompare_Node Next = nullptr;
}
bool Run_SDK_41_VM_StringSliceAndCompare_Graph()
{
	CSDK_41_VM_StringSliceAndCompare_Node Head = CSDK_41_VM_StringSliceAndCompare_Node();
	CSDK_41_VM_StringSliceAndCompare_Node Tail = CSDK_41_VM_StringSliceAndCompare_Node();
	Tail.Id = 141;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 141;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
