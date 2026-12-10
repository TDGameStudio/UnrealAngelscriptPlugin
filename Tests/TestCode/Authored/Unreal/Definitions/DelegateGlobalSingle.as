/**
 * @summary Global dynamic single-cast delegate declaration, binding, execution, inspection, and clearing.
 * @topic Unreal, Definitions, GameTest, UnrealApiBind, RuntimeTest
 */

/**
 * @begin global-dynamic-single-lifecycle
 * @summary Bind, execute, inspect, and clear global DECLARE_DYNAMIC_DELEGATE variants.
 */
DECLARE_DYNAMIC_DELEGATE(FGlobalVoidDel);
DECLARE_DYNAMIC_DELEGATE_RetVal_TwoParams(int32, FGlobalAddDel, int32, A, int32, B);

UCLASS()
class UGlobalSingleReceiver : UObject
{
	int32 Hits = 0;

	UFUNCTION()
	void OnPing()
	{
		Hits += 1;
	}

	UFUNCTION()
	int32 AddValues(int32 A, int32 B)
	{
		Hits += 10;
		return A + B;
	}
}

int VerifyGroup()
{
	UGlobalSingleReceiver Recv = Cast<UGlobalSingleReceiver>(NewObject(GetTransientPackage(), UGlobalSingleReceiver::StaticClass()));

	FGlobalVoidDel VoidDel;
	if (VoidDel.IsBound()) return 1;
	VoidDel.ExecuteIfBound();
	if (Recv.Hits != 0) return 2;

	VoidDel.BindUFunction(Recv, FName("OnPing"));
	if (!VoidDel.IsBound()) return 3;
	VoidDel.Execute();
	if (Recv.Hits != 1) return 6;

	VoidDel.Clear();
	if (VoidDel.IsBound()) return 7;

	FGlobalAddDel AddDel;
	AddDel.BindUFunction(Recv, FName("AddValues"));
	if (!AddDel.IsBound()) return 8;
	if (AddDel.Execute(17, 25) != 42) return 9;
	if (Recv.Hits != 11) return 10;
	return 0;
}
/** @end */
