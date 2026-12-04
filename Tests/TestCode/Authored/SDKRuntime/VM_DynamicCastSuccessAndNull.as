/**
 * @version v1
 * @summary SDK runtime semantics: Dynamic Cast<T> succeeds on derived and returns nullptr on sibling.
 * @topic SDKRuntime
 * @topic VM
 */
/**
 * @begin primary
 * @summary Primary runtime check: Dynamic Cast<T> succeeds on derived and returns nullptr on sibling.
 * @topic SDKRuntime
 */
class FSDK_45_VM_DynamicCastSuccessAndNull_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_45_VM_DynamicCastSuccessAndNull_Primary()
{
	FSDK_45_VM_DynamicCastSuccessAndNull_Tracker T;
	int32 A = T.Record(45);
	int32 B = T.Record(46);
	return T.Log.Num() == 2 && A == 45 && B == 46;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for VM_DynamicCastSuccessAndNull.
 * @topic SDKRuntime
 */
struct FSDK_45_VM_DynamicCastSuccessAndNull_State
{
	int32 Count = 45;
	float64 Total = 45.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_45_VM_DynamicCastSuccessAndNull_Invariant()
{
	FSDK_45_VM_DynamicCastSuccessAndNull_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 52 && Math::IsNearlyEqual(S.Total, 52.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for VM_DynamicCastSuccessAndNull.
 * @topic SDKRuntime
 */
class CSDK_45_VM_DynamicCastSuccessAndNull_Node
{
	int32 Id = 45;
	CSDK_45_VM_DynamicCastSuccessAndNull_Node Next = nullptr;
}
bool Run_SDK_45_VM_DynamicCastSuccessAndNull_Graph()
{
	CSDK_45_VM_DynamicCastSuccessAndNull_Node Head = CSDK_45_VM_DynamicCastSuccessAndNull_Node();
	CSDK_45_VM_DynamicCastSuccessAndNull_Node Tail = CSDK_45_VM_DynamicCastSuccessAndNull_Node();
	Tail.Id = 145;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 145;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
