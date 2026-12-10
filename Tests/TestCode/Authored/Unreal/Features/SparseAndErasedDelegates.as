/**
 * @summary Signature-erased _FScriptDelegate / _FMulticastScriptDelegate and __DelegateSignature coverage.
 * @topic Unreal, Features, GameTest, UnrealApiBind, RuntimeTest
 */

/**
 * @begin erased-single-and-multicast
 * @summary Validate _FScriptDelegate and _FMulticastScriptDelegate using __DelegateSignature.
 */
DECLARE_DYNAMIC_DELEGATE_OneParam(FErasedSingleSig, int32, Value);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FErasedMultiSig, int32, Value);

UCLASS()
class UErasedReceiver : UObject
{
	UFUNCTION()
	void Handle(int32 Value) {}
}

int VerifyGroup()
{
	UErasedReceiver R = Cast<UErasedReceiver>(NewObject(GetTransientPackage(), UErasedReceiver::StaticClass()));

	FErasedSingleSig TypedSingle;
	UDelegateFunction SingleSig = __DelegateSignature(TypedSingle);
	if (SingleSig == nullptr) return 1;

	_FScriptDelegate ErasedSingle;
	if (ErasedSingle.IsBound()) return 2;
	ErasedSingle.BindUFunction(R, FName("Handle"), SingleSig);
	if (!ErasedSingle.IsBound()) return 3;
	if (ErasedSingle.GetUObject() != R || ErasedSingle.GetFunctionName() != FName("Handle")) return 4;
	ErasedSingle.Clear();
	if (ErasedSingle.IsBound()) return 5;

	FErasedMultiSig TypedMulti;
	UDelegateFunction MultiSig = __DelegateSignature(TypedMulti);
	if (MultiSig == nullptr) return 6;

	_FMulticastScriptDelegate ErasedMulti;
	if (ErasedMulti.IsBound()) return 7;
	ErasedMulti.AddUFunction(R, FName("Handle"), MultiSig);
	if (!ErasedMulti.IsBound()) return 8;
	ErasedMulti.Unbind(R, FName("Handle"));
	if (ErasedMulti.IsBound()) return 9;

	ErasedMulti.AddUFunction(R, FName("Handle"), MultiSig);
	ErasedMulti.UnbindObject(R);
	if (ErasedMulti.IsBound()) return 10;
	return 0;
}
/** @end */
