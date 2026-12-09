/**
 * @version v1
 * @summary RuntimeFail exception cases for dynamic single-cast, multicast, and erased delegates.
 * @topic Unreal
 * @topic UnrealApiBind
 */
/**
 * @begin unbound-dynamic-execute
 * @summary Calling Execute() on an unbound dynamic delegate throws.
 * @topic RuntimeFail
 */
DECLARE_DYNAMIC_DELEGATE_OneParam(FRtUnboundDel, int32, Value);
void RunFault()
{
	FRtUnboundDel Del;
	Del.Execute(1);
}
/** @end */
/**
 * @begin bind-null-object
 * @summary BindUFunction with nullptr object throws.
 * @topic RuntimeFail
 */
void RunFault()
{
	UObject NullObj = nullptr;
	FWidgetAnimationDynamicEvent Del;
	Del.BindUFunction(NullObj, FName("Anything"));
}
/** @end */
/**
 * @begin add-null-object
 * @summary AddUFunction with nullptr object throws.
 * @topic RuntimeFail
 */
void RunFault()
{
	UObject NullObj = nullptr;
	FOnButtonClickedEvent Del;
	Del.AddUFunction(NullObj, FName("Anything"));
}
/** @end */
/**
 * @begin bind-missing-function
 * @summary BindUFunction with nonexistent FName throws.
 * @topic RuntimeFail
 */
UCLASS() class URtEmptyTarget : UObject {}
void RunFault()
{
	URtEmptyTarget T = Cast<URtEmptyTarget>(NewObject(GetTransientPackage(), URtEmptyTarget::StaticClass()));
	FWidgetAnimationDynamicEvent Del;
	Del.BindUFunction(T, FName("DoesNotExist"));
}
/** @end */
/**
 * @begin bind-non-ufunction
 * @summary BindUFunction targeting a non-UFUNCTION script method throws.
 * @topic RuntimeFail
 */
UCLASS() class URtNonUFnTarget : UObject { void PlainMethod() {} }
void RunFault()
{
	URtNonUFnTarget T = Cast<URtNonUFnTarget>(NewObject(GetTransientPackage(), URtNonUFnTarget::StaticClass()));
	FWidgetAnimationDynamicEvent Del;
	Del.BindUFunction(T, FName("PlainMethod"));
}
/** @end */
/**
 * @begin bind-signature-mismatch-param-type
 * @summary BindUFunction with incompatible parameter type throws.
 * @topic RuntimeFail
 */
UCLASS() class URtWrongParamTarget : UObject { UFUNCTION() void TakeStr(FString S) {} }
void RunFault()
{
	URtWrongParamTarget T = Cast<URtWrongParamTarget>(NewObject(GetTransientPackage(), URtWrongParamTarget::StaticClass()));
	FWidgetAnimationDynamicEvent Del;
	Del.BindUFunction(T, FName("TakeStr"));
}
/** @end */
/**
 * @begin bind-signature-mismatch-return-type
 * @summary BindUFunction with incompatible return type throws.
 * @topic RuntimeFail
 */
UCLASS() class URtWrongRetTarget : UObject { UFUNCTION() int32 RetInt() { return 1; } }
void RunFault()
{
	URtWrongRetTarget T = Cast<URtWrongRetTarget>(NewObject(GetTransientPackage(), URtWrongRetTarget::StaticClass()));
	FWidgetAnimationDynamicEvent Del;
	Del.BindUFunction(T, FName("RetInt"));
}
/** @end */
/**
 * @begin erased-null-signature
 * @summary Signature-erased _FScriptDelegate::BindUFunction with nullptr signature throws.
 * @topic RuntimeFail
 */
UCLASS() class URtErasedTarget : UObject { UFUNCTION() void Ping() {} }
void RunFault()
{
	URtErasedTarget T = Cast<URtErasedTarget>(NewObject(GetTransientPackage(), URtErasedTarget::StaticClass()));
	_FScriptDelegate Erased;
	UDelegateFunction NullSig = nullptr;
	Erased.BindUFunction(T, FName("Ping"), NullSig);
}
/** @end */
