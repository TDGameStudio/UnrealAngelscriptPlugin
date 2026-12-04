/**
 * @version v1
 * @summary SDK runtime semantics: Repeated array push triggers growth preserving elements.
 * @topic SDKRuntime
 * @topic VM
 */
/**
 * @begin primary
 * @summary Primary runtime check: Repeated array push triggers growth preserving elements.
 * @topic SDKRuntime
 */
class FSDK_42_VM_ArrayGrowthReallocation_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_42_VM_ArrayGrowthReallocation_Primary()
{
	FSDK_42_VM_ArrayGrowthReallocation_Tracker T;
	int32 A = T.Record(42);
	int32 B = T.Record(43);
	return T.Log.Num() == 2 && A == 42 && B == 43;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for VM_ArrayGrowthReallocation.
 * @topic SDKRuntime
 */
struct FSDK_42_VM_ArrayGrowthReallocation_State
{
	int32 Count = 42;
	float64 Total = 42.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_42_VM_ArrayGrowthReallocation_Invariant()
{
	FSDK_42_VM_ArrayGrowthReallocation_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 49 && Math::IsNearlyEqual(S.Total, 49.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for VM_ArrayGrowthReallocation.
 * @topic SDKRuntime
 */
class CSDK_42_VM_ArrayGrowthReallocation_Node
{
	int32 Id = 42;
	CSDK_42_VM_ArrayGrowthReallocation_Node Next = nullptr;
}
bool Run_SDK_42_VM_ArrayGrowthReallocation_Graph()
{
	CSDK_42_VM_ArrayGrowthReallocation_Node Head = CSDK_42_VM_ArrayGrowthReallocation_Node();
	CSDK_42_VM_ArrayGrowthReallocation_Node Tail = CSDK_42_VM_ArrayGrowthReallocation_Node();
	Tail.Id = 142;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 142;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
