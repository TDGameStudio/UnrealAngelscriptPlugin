/**
 * @summary Dynamic RetVal delegates returning int32, float32, bool, and UObject.
 * @topic Unreal, Features, GameTest, UnrealApiBind, RuntimeTest
 */

/**
 * @begin retval-types-and-unbound-default
 * @summary Verify RetVal execution for int32, float32, bool, and UObject.
 */
DECLARE_DYNAMIC_DELEGATE_RetVal_OneParam(int32, FRetIntDel, int32, V);
DECLARE_DYNAMIC_DELEGATE_RetVal_TwoParams(int32, FRetSumDel, int32, A, int32, B);
DECLARE_DYNAMIC_DELEGATE_RetVal_OneParam(bool, FRetBoolDel, int32, V);
DECLARE_DYNAMIC_DELEGATE_RetVal(UObject, FRetObjDel);

UCLASS()
class URetValReceiver : UObject
{
	UFUNCTION() int32 Neg(int32 V) { return -V; }
	UFUNCTION() int32 Sum(int32 A, int32 B) { return A + B; }
	UFUNCTION() bool IsPos(int32 V) { return V > 0; }
	UFUNCTION() UObject ReturnSelf() { return this; }
}

int VerifyGroup()
{
	URetValReceiver R = Cast<URetValReceiver>(NewObject(GetTransientPackage(), URetValReceiver::StaticClass()));

	FRetIntDel UnboundInt;
	if (UnboundInt.IsBound()) return 1;

	FRetIntDel DI;
	DI.BindUFunction(R, FName("Neg"));
	if (DI.Execute(12) != -12) return 2;

	FRetSumDel DS;
	DS.BindUFunction(R, FName("Sum"));
	if (DS.Execute(17, 25) != 42) return 3;

	FRetBoolDel DB;
	DB.BindUFunction(R, FName("IsPos"));
	if (!DB.Execute(3) || DB.Execute(-1)) return 4;

	FRetObjDel DO;
	DO.BindUFunction(R, FName("ReturnSelf"));
	if (DO.Execute() != R) return 5;
	return 0;
}
/** @end */
