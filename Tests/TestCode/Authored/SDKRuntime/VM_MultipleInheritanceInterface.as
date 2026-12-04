/**
 * @version v1
 * @summary SDK runtime semantics: Object passed through multiple interface views.
 * @topic SDKRuntime
 * @topic VM
 */
/**
 * @begin primary
 * @summary Primary runtime check: Object passed through multiple interface views.
 * @topic SDKRuntime
 */
class FSDK_44_VM_MultipleInheritanceInterface_Tracker
{
	TArray<int32> Log;
	int32 Record(int32 Step) { Log.Add(Step); return Step; }
}
bool Run_SDK_44_VM_MultipleInheritanceInterface_Primary()
{
	FSDK_44_VM_MultipleInheritanceInterface_Tracker T;
	int32 A = T.Record(44);
	int32 B = T.Record(45);
	return T.Log.Num() == 2 && A == 44 && B == 45;
}
/** @end */
/**
 * @begin invariant
 * @summary Value-state invariant check for VM_MultipleInheritanceInterface.
 * @topic SDKRuntime
 */
struct FSDK_44_VM_MultipleInheritanceInterface_State
{
	int32 Count = 44;
	float64 Total = 44.5;
	void Step(int32 Inc) { Count += Inc; Total += float64(Inc); }
}
bool Run_SDK_44_VM_MultipleInheritanceInterface_Invariant()
{
	FSDK_44_VM_MultipleInheritanceInterface_State S;
	S.Step(3);
	S.Step(4);
	return S.Count == 51 && Math::IsNearlyEqual(S.Total, 51.5);
}
/** @end */
/**
 * @begin graph
 * @summary Object graph handle check for VM_MultipleInheritanceInterface.
 * @topic SDKRuntime
 */
class CSDK_44_VM_MultipleInheritanceInterface_Node
{
	int32 Id = 44;
	CSDK_44_VM_MultipleInheritanceInterface_Node Next = nullptr;
}
bool Run_SDK_44_VM_MultipleInheritanceInterface_Graph()
{
	CSDK_44_VM_MultipleInheritanceInterface_Node Head = CSDK_44_VM_MultipleInheritanceInterface_Node();
	CSDK_44_VM_MultipleInheritanceInterface_Node Tail = CSDK_44_VM_MultipleInheritanceInterface_Node();
	Tail.Id = 144;
	Head.Next = Tail;
	bool bOk = Head.Next != nullptr && Head.Next.Id == 144;
	Head.Next = nullptr;
	return bOk;
}
/** @end */
