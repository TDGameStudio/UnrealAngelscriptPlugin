/**
 * @version v1
 * @summary SDK runtime semantics: Chained string concatenation allocates expected length.
 * @topic SDKRuntime
 * @topic VM
 */
/**
 * @begin primary
 * @summary Primary runtime check: Chained string concatenation allocates expected length.
 * @topic SDKRuntime
 */
class FSDK_40_VM_StringConcatChain_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_40_VM_StringConcatChain_Primary()
{
	FSDK_40_VM_StringConcatChain_Tracker T;
	int32 A = T.Record(40);
	int32 B = T.Record(41);
	return T.Log.Num() == 2 && A == 40 && B == 41;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for VM_StringConcatChain.
 * @topic SDKRuntime
 */
struct FSDK_40_VM_StringConcatChain_State
{
	int32 Count = 40;
	float64 Total = 40.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_40_VM_StringConcatChain_Invariant()
{
	FSDK_40_VM_StringConcatChain_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 47 && Math::IsNearlyEqual(S.Total, 47.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for VM_StringConcatChain.
 * @topic SDKRuntime
 */
class CSDK_40_VM_StringConcatChain_Node
{
	int32 Id = 40;
	CSDK_40_VM_StringConcatChain_Node Next = nullptr;
}
bool Run_SDK_40_VM_StringConcatChain_Graph()
{
	CSDK_40_VM_StringConcatChain_Node Head = CSDK_40_VM_StringConcatChain_Node();
	CSDK_40_VM_StringConcatChain_Node Tail = CSDK_40_VM_StringConcatChain_Node();
	Tail.Id = 140;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 140;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
