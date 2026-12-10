/**
 * @summary Migrated Definitions UFunctionCompileFail scenarios (50 cases).
 * @topic Unreal, Definitions, GameTest, CompileFail
 */

/**
 * @begin auto-parameter-type
 * @summary A UFUNCTION parameter may not be typed auto. UFUNCTION signatures need a concrete reflected type, and auto is not one. This file is the illegal program itself.
 */
class AUFuncPNAutoActor : AActor
{
	// Illegal UFUNCTION whose parameter type is auto.
	UFUNCTION()
	void Foo(auto X)
	{
	}
}
/** @end */

/**
 * @begin blueprint-callable-parent-signature-mismatch
 * @summary A child BlueprintCallable may not change the parent signature. ComputeValue takes int on the base and FString on the child. This file is the illegal program itself.
 */
UCLASS()
class ACoverageUFunctionCallableMismatchBaseActor : AActor
{
	// Parent BlueprintCallable with an int parameter.
	UFUNCTION(BlueprintCallable)
	int ComputeValue(int Value)
	{
		return Value;
	}
}

UCLASS()
class ACoverageUFunctionCallableMismatchChildActor : ACoverageUFunctionCallableMismatchBaseActor
{
	// Illegal child BlueprintCallable whose parameter type does not match the parent.
	UFUNCTION(BlueprintCallable)
	int ComputeValue(FString Value)
	{
		return Value.Len();
	}
}
/** @end */

/**
 * @begin blueprint-event-and-override-conflict
 * @summary A UFUNCTION cannot be both BlueprintEvent and BlueprintOverride. Those specifiers are exclusive. This file is the illegal program itself.
 */
UCLASS()
class ACoverageUFunctionConflictActor : AActor
{
	// Illegal UFUNCTION mixing BlueprintEvent and BlueprintOverride.
	UFUNCTION(BlueprintEvent, BlueprintOverride)
	void Conflict()
	{
	}
}
/** @end */

/**
 * @begin blueprint-event-non-void-return
 * @summary A BlueprintEvent UFUNCTION must return void. GetVal returning int is illegal. This file is the illegal program itself.
 * @topic Deferred
 */
class AUFuncBPEvNVActor : AActor
{
	// Illegal BlueprintEvent that returns int instead of void.
	UFUNCTION(BlueprintEvent)
	int GetVal()
	{
		return 0;
	}
}
/** @end */

/**
 * @begin blueprint-override-missing-parent-event
 * @summary BlueprintOverride requires a parent BlueprintEvent of the same name. The child declares MissingOverride, but the base class has no such event. This file is the illegal program itself.
 */
UCLASS()
class ACoverageUFunctionMissingOverrideBaseActor : AActor
{
}

UCLASS()
class ACoverageUFunctionMissingOverrideChildActor : ACoverageUFunctionMissingOverrideBaseActor
{
	// Illegal BlueprintOverride with no parent event to override.
	UFUNCTION(BlueprintOverride)
	void MissingOverride()
	{
	}
}
/** @end */

/**
 * @begin blueprint-override-parent-not-event
 * @summary BlueprintOverride requires the parent method to be a BlueprintEvent. The base NotAnEvent is only BlueprintCallable, so the child override is illegal. This file is the illegal program itself.
 */
UCLASS()
class ACoverageUFunctionNonEventBaseActor : AActor
{
	// Parent BlueprintCallable method that is not an event.
	UFUNCTION(BlueprintCallable)
	void NotAnEvent()
	{
	}
}

UCLASS()
class ACoverageUFunctionNonEventChildActor : ACoverageUFunctionNonEventBaseActor
{
	// Illegal BlueprintOverride of a non-event parent method.
	UFUNCTION(BlueprintOverride)
	void NotAnEvent()
	{
	}
}
/** @end */

/**
 * @begin blueprint-override-signature-mismatch
 * @summary A BlueprintOverride must match the parent event signature. The child ComputeValue takes FString while the parent event takes int. This file is the illegal program itself.
 */
UCLASS()
class ACoverageUFunctionMismatchBaseActor : AActor
{
	// Parent BlueprintEvent with an int parameter.
	UFUNCTION(BlueprintEvent)
	int ComputeValue(int Value)
	{
		return Value + 1;
	}
}

UCLASS()
class ACoverageUFunctionMismatchChildActor : ACoverageUFunctionMismatchBaseActor
{
	// Illegal BlueprintOverride whose parameter type does not match the parent event.
	UFUNCTION(BlueprintOverride)
	int ComputeValue(FString Value)
	{
		return Value.Len();
	}
}
/** @end */

/**
 * @begin blueprint-pure-non-const-void
 * @summary BlueprintPure on a non-const void method is rejected. Pure functions need a result, and Mutate() has neither a return value nor const. This file is the illegal program itself.
 */
class AUFuncPureNCActr : AActor
{
	// Illegal BlueprintPure void mutator with no result.
	UFUNCTION(BlueprintPure)
	void Mutate()
	{
	}
}
/** @end */

/**
 * @begin blueprint-pure-without-result
 * @summary BlueprintPure must have a return value or an out parameter. PureWithoutResult is a void method with neither. This file is the illegal program itself.
 */
UCLASS()
class ACoverageUFunctionPureWithoutResultActor : AActor
{
	// Illegal BlueprintPure void method with no result.
	UFUNCTION(BlueprintPure)
	void PureWithoutResult()
	{
	}
}
/** @end */

/**
 * @begin duplicate-blueprint-event-in-superclass
 * @summary A BlueprintEvent already specified in an AngelScript superclass cannot be redeclared on the child. ComputeParentEvent is final on the parent. This file is the illegal program itself.
 */
UCLASS()
class ACoverageUFunctionParentEventBaseActor : AActor
{
	// Parent BlueprintEvent that the child illegally redeclares.
	UFUNCTION(BlueprintEvent)
	int ComputeParentEvent(int Value)
	{
		return Value + 1;
	}
}

UCLASS()
class ACoverageUFunctionParentEventChildActor : ACoverageUFunctionParentEventBaseActor
{
	// Illegal child BlueprintEvent that redeclares the parent event.
	UFUNCTION(BlueprintEvent)
	int ComputeParentEvent(int Value)
	{
		return Value + 2;
	}
}
/** @end */

/**
 * @begin duplicate-parameter-names
 * @summary Two UFUNCTION parameters may not share a name. X is declared first as int and again as float, so the signature is illegal. This file is the illegal program itself.
 */
class AUFuncPNDupNameActor : AActor
{
	// Illegal UFUNCTION that reuses the parameter name X.
	UFUNCTION()
	void Foo(int X, float X)
	{
	}
}
/** @end */

/**
 * @begin duplicate-specifier
 * @summary A UFUNCTION specifier may not be repeated. BlueprintCallable listed twice is illegal. This file is the illegal program itself.
 * @topic Deferred
 */
class AUFuncDupSpecActor : AActor
{
	// Illegal UFUNCTION that repeats BlueprintCallable.
	UFUNCTION(BlueprintCallable, BlueprintCallable)
	void Foo()
	{
	}
}
/** @end */

/**
 * @begin duplicate-u-function-name-overload
 * @summary UFUNCTION names must be unique on a class. Overloading Duplicate with a second parameter list is illegal. This file is the illegal program itself.
 */
UCLASS()
class ACoverageUFunctionDuplicateNameActor : AActor
{
	// First Duplicate UFUNCTION with no parameters.
	UFUNCTION()
	void Duplicate()
	{
	}

	// Illegal second Duplicate UFUNCTION with an int parameter.
	UFUNCTION()
	void Duplicate(int Value)
	{
	}
}
/** @end */

/**
 * @begin empty-specifier-lone-comma
 * @summary A UFUNCTION specifier list may not be an empty comma. UFUNCTION(,) has no specifier name. This file is the illegal program itself.
 */
class AUFuncEmptyCommaActor : AActor
{
	// Illegal UFUNCTION whose specifier list is a lone comma.
	UFUNCTION(,)
	void Foo()
	{
	}
}
/** @end */

/**
 * @begin function-pointer-parameter-type
 * @summary A UFUNCTION may not take a function-pointer parameter. void() is not a reflected UFUNCTION parameter type. This file is the illegal program itself.
 */
class AUFuncPNFuncPtrActor : AActor
{
	// Illegal UFUNCTION whose parameter type is a function pointer.
	UFUNCTION()
	void Foo(void() Callback)
	{
	}
}
/** @end */

/**
 * @begin global-blueprint-event
 * @summary A global UFUNCTION may not be marked BlueprintEvent. Events belong on a UCLASS, not on a free function. This file is the illegal program itself.
 */
// Illegal global BlueprintEvent UFUNCTION.
UFUNCTION(BlueprintEvent)
int BadGlobalEvent()
{
	return 1;
}
/** @end */

/**
 * @begin global-blueprint-override
 * @summary A global UFUNCTION may not be BlueprintOverride. Overrides belong on a UCLASS that has a parent event. This file is the illegal program itself.
 */
// Illegal global BlueprintOverride UFUNCTION.
UFUNCTION(BlueprintOverride)
void BadGlobalOverride()
{
}
/** @end */

/**
 * @begin global-scope-u-function
 * @summary A UFUNCTION at global scope is rejected. UFUNCTION methods belong on a UCLASS or the generated statics class, not as a bare global. This file is the illegal program itself.
 * @topic Deferred
 */
// Illegal global UFUNCTION with no owning class.
UFUNCTION()
void GlobalFunc()
{
}
/** @end */

/**
 * @begin haze-crumb-function-specifier
 * @summary The retired Haze CrumbFunction specifier is unknown. It is not a legal UFUNCTION specifier on this fork. This file is the illegal program itself.
 */
UCLASS()
class ACoverageUFunctionHazeCrumbFunctionActor : AActor
{
	// Illegal UFUNCTION using the retired CrumbFunction specifier.
	UFUNCTION(CrumbFunction)
	void HazeCrumbFunction()
	{
	}
}
/** @end */

/**
 * @begin haze-dev-function-specifier
 * @summary The retired Haze DevFunction specifier is unknown. It is not a legal UFUNCTION specifier on this fork. This file is the illegal program itself.
 */
UCLASS()
class ACoverageUFunctionHazeDevFunctionActor : AActor
{
	// Illegal UFUNCTION using the retired DevFunction specifier.
	UFUNCTION(DevFunction)
	void HazeDevFunction()
	{
	}
}
/** @end */

/**
 * @begin haze-net-function-specifier
 * @summary The retired Haze NetFunction specifier is unknown. It is not a legal UFUNCTION specifier on this fork. This file is the illegal program itself.
 */
UCLASS()
class ACoverageUFunctionHazeNetFunctionActor : AActor
{
	// Illegal UFUNCTION using the retired NetFunction specifier.
	UFUNCTION(NetFunction)
	void HazeNetFunction()
	{
	}
}
/** @end */

/**
 * @begin keyword-as-parameter-name
 * @summary A UFUNCTION parameter may not be named with a language keyword. class is reserved, so int class is not a legal parameter. This file is the illegal program itself.
 */
class AUFuncPNKeywordActor : AActor
{
	// Illegal UFUNCTION whose parameter name is the keyword class.
	UFUNCTION()
	void Foo(int class)
	{
	}
}
/** @end */

/**
 * @begin lowercase-specifier
 * @summary UFUNCTION specifiers are case-sensitive. blueprintcallable is not the BlueprintCallable specifier, so the declaration is illegal. This file is the illegal program itself.
 * @topic Deferred
 */
class AUFuncCaseActor : AActor
{
	// Illegal UFUNCTION using a lowercase specifier token.
	UFUNCTION(blueprintcallable)
	void Foo()
	{
	}
}
/** @end */

/**
 * @begin missing-closing-parenthesis
 * @summary A UFUNCTION annotation must close its parenthesis list. UFUNCTION( without a matching ) is illegal and the method that follows cannot be parsed. This file is the illegal program itself.
 */
class AUFuncMisParenActor : AActor
{
	UFUNCTION( void Foo() { }
}
/** @end */

/**
 * @begin native-callable-collision
 * @summary A BlueprintCallable UFUNCTION may not collide with a native AActor method. SetActorHiddenInGame is already specified on AActor. This file is the illegal program itself.
 */
UCLASS()
class ACoverageUFunctionNativeCollisionActor : AActor
{
	// Illegal BlueprintCallable that collides with a native AActor method.
	UFUNCTION(BlueprintCallable)
	void SetActorHiddenInGame(bool bNewHidden)
	{
	}
}
/** @end */

/**
 * @begin network-blueprint-override-conflict
 * @summary A network UFUNCTION cannot also be BlueprintOverride. Server plus BlueprintOverride is treated as an event/override conflict. This file is the illegal program itself.
 */
UCLASS()
class ACoverageUFunctionNetOverrideConflictActor : AActor
{
	// Illegal UFUNCTION mixing Server and BlueprintOverride.
	UFUNCTION(Server, BlueprintOverride)
	void Conflict()
	{
	}
}
/** @end */

/**
 * @begin non-existent-parameter-type
 * @summary A UFUNCTION parameter whose type does not exist is rejected. FNonExistentType is not a registered script or engine type, so the declaration cannot be bound. This file is the illegal program itself.
 */
class AUFuncPNBadTypeActor : AActor
{
	// Illegal UFUNCTION whose parameter type is not registered.
	UFUNCTION()
	void Foo(FNonExistentType Param)
	{
	}
}
/** @end */

/**
 * @begin non-existent-return-type
 * @summary A UFUNCTION whose return type does not exist is rejected. FNonExistentType is not a registered script or engine type, so the result cannot be bound. This file is the illegal program itself.
 */
class AUFuncPNBadRetActor : AActor
{
	// Illegal UFUNCTION whose return type is not registered.
	UFUNCTION()
	FNonExistentType Foo()
	{
	}
}
/** @end */

/**
 * @begin numeric-literal-specifier
 * @summary A UFUNCTION specifier must be an identifier, not a numeric literal. 999 is not a legal specifier. This file is the illegal program itself.
 */
class AUFuncNumSpecActor : AActor
{
	// Illegal UFUNCTION whose specifier is a numeric literal.
	UFUNCTION(999)
	void Foo()
	{
	}
}
/** @end */

/**
 * @begin optional-u-struct-parameter
 * @summary A TOptional USTRUCT UFUNCTION parameter is unsupported. AcceptOptional takes TOptional of a script struct, which is not a valid parameter type. This file is the illegal program itself.
 */
USTRUCT(BlueprintType)
struct FUFunctionOptionalParameterPayload
{
	UPROPERTY()
	int Value = 0;
}

UCLASS()
class ACoverageUFunctionOptionalParameterActor : AActor
{
	// Illegal UFUNCTION whose parameter is TOptional of a USTRUCT.
	UFUNCTION()
	void AcceptOptional(TOptional<FUFunctionOptionalParameterPayload> Value)
	{
	}
}
/** @end */

/**
 * @begin reference-to-non-existent-type
 * @summary A UFUNCTION reference parameter whose pointee type does not exist is rejected. FNonExistent is not a registered type, so the &in slot cannot be bound. This file is the illegal program itself.
 */
class AUFuncPNRefBadActor : AActor
{
	// Illegal UFUNCTION whose reference parameter type is not registered.
	UFUNCTION()
	void Foo(FNonExistent&in Ref)
	{
	}
}
/** @end */

/**
 * @begin server-and-client-conflict
 * @summary Server and Client may not appear on the same UFUNCTION. Those specifiers select exclusive RPC endpoints, so combining them is illegal. This file is the illegal program itself.
 * @topic Deferred
 */
class AUFuncSvrCliActor : AActor
{
	// Illegal UFUNCTION that mixes Server and Client.
	UFUNCTION(Server, Client)
	void Foo()
	{
	}
}
/** @end */

/**
 * @begin server-and-net-multicast-conflict
 * @summary Server and NetMulticast may not appear on the same UFUNCTION. Those specifiers select exclusive RPC endpoints, so combining them is illegal. This file is the illegal program itself.
 * @topic Deferred
 */
class AUFuncSvrMCActor : AActor
{
	// Illegal UFUNCTION that mixes Server and NetMulticast.
	UFUNCTION(Server, NetMulticast)
	void Foo()
	{
	}
}
/** @end */

/**
 * @begin static-network-specifier
 * @summary A static UFUNCTION cannot use network specifiers. Server on a global function is illegal. This file is the illegal program itself.
 */
// Illegal static UFUNCTION using a Server specifier.
UFUNCTION(Server)
void StaticServerAction()
{
}
/** @end */

/**
 * @begin struct-member-u-function
 * @summary A USTRUCT may not declare UFUNCTION members. Structs are value types and do not generate UFunction objects. This file is the illegal program itself.
 */
USTRUCT()
struct FBadFunctionStruct
{
	// Illegal UFUNCTION on a USTRUCT member.
	UFUNCTION()
	int BadMember()
	{
		return 1;
	}
}
/** @end */

/**
 * @begin t-array-non-existent-element-type
 * @summary A UFUNCTION TArray parameter whose element type does not exist is rejected. FBogus is not a registered type, so TArray<FBogus> cannot be bound. This file is the illegal program itself.
 */
class AUFuncPNArrBadActor : AActor
{
	// Illegal UFUNCTION whose TArray element type is not registered.
	UFUNCTION()
	void Foo(TArray<FBogus> Items)
	{
	}
}
/** @end */

/**
 * @begin trailing-garbage-after-u-function
 * @summary Tokens may not appear between UFUNCTION() and the method it annotates. The garbage identifier is illegal. This file is the illegal program itself.
 */
class AUFuncGarbageActor : AActor
{
	// Illegal UFUNCTION with a garbage token between the annotation and the method.
	UFUNCTION() garbage void Foo() { }
}
/** @end */

/**
 * @begin triple-duplicate-parameter-names
 * @summary Three UFUNCTION parameters may not share a name. A is declared three times as int, so the signature is illegal. This file is the illegal program itself.
 */
class AUFuncPNTripleDupActor : AActor
{
	// Illegal UFUNCTION that reuses the parameter name A three times.
	UFUNCTION()
	void Foo(int A, int A, int A)
	{
	}
}
/** @end */

/**
 * @begin t-subclass-of-non-u-object
 * @summary TSubclassOf may only wrap a UObject-derived class. int is not a UObject, so TSubclassOf<int> is rejected as a UFUNCTION parameter. This file is the illegal program itself.
 */
class AUFuncPNSubNonObjActor : AActor
{
	// Illegal UFUNCTION whose TSubclassOf argument is not a UObject class.
	UFUNCTION()
	void Foo(TSubclassOf<int> C)
	{
	}
}
/** @end */

/**
 * @begin u-function-on-constructor
 * @summary UFUNCTION may not annotate a constructor. AUFuncCtorActor() is a constructor, not a reflected method. This file is the illegal program itself.
 */
class AUFuncCtorActor : AActor
{
	// Illegal UFUNCTION annotating the class constructor.
	UFUNCTION()
	AUFuncCtorActor()
	{
	}
}
/** @end */

/**
 * @begin u-function-on-property
 * @summary UFUNCTION may not annotate a property. int X is a field, not a method, so the specifier is illegal. This file is the illegal program itself.
 */
class AUFuncOnPropActor : AActor
{
	UFUNCTION()
	int X = 0;
}
/** @end */

/**
 * @begin u-function-reference-return
 * @summary A UFUNCTION cannot return a reference. ReturnStoredValueRef returns int& to a property, which is unsupported. This file is the illegal program itself.
 */
UCLASS()
class ACoverageUFunctionReferenceReturnActor : AActor
{
	UPROPERTY()
	int StoredValue = 7;

	// Illegal UFUNCTION that returns a reference to a member.
	UFUNCTION()
	int& ReturnStoredValueRef()
	{
		return StoredValue;
	}
}
/** @end */

/**
 * @begin unknown-function-specifier
 * @summary An unknown UFUNCTION specifier is rejected. InvalidSpecifier is not a legal function specifier, so the declaration cannot be generated. This file is the illegal program itself.
 */
class AUFuncInvalidActor : AActor
{
	// Illegal UFUNCTION using an unknown specifier.
	UFUNCTION(InvalidSpecifier)
	void Foo()
	{
	}
}
/** @end */

/**
 * @begin unknown-specifier-on-method
 * @summary An unknown UFUNCTION specifier on a generated method is rejected. DefinitelyUnknownSpecifier is not a legal function specifier. This file is the illegal program itself.
 */
UCLASS()
class ACoverageUFunctionUnknownSpecifierActor : AActor
{
	// Illegal UFUNCTION using DefinitelyUnknownSpecifier.
	UFUNCTION(DefinitelyUnknownSpecifier)
	void UnknownSpecifier()
	{
	}
}
/** @end */

/**
 * @begin u-param-macro-syntax
 * @summary UPARAM is not AngelScript parameter syntax. The C++ macro form UPARAM(DisplayName="Input Value") int Value is rejected by the parser. This file is the illegal program itself.
 * @topic Deferred
 */
UCLASS()
class ACoverageUFunctionInvalidUParamActor : AActor
{
	// Illegal UFUNCTION using UPARAM macro-style parameter syntax.
	UFUNCTION(BlueprintCallable)
	void InvalidUPARAM(UPARAM(DisplayName="Input Value") int Value)
	{
	}
}
/** @end */

/**
 * @begin void-parameter-type
 * @summary A UFUNCTION may not take a void parameter. void is a result kind, not a value that can occupy a parameter slot. This file is the illegal program itself.
 */
class AUFuncPNVoidActor : AActor
{
	// Illegal UFUNCTION whose parameter type is void.
	UFUNCTION()
	void Foo(void Param)
	{
	}
}
/** @end */

/**
 * @begin with-validation-companion-parameter-mismatch
 * @summary A WithValidation companion must use the same parameters as the RPC. The validate method takes FString while the server method takes int. This file is the illegal program itself.
 */
UCLASS()
class ACoverageUFunctionBadValidateParamsActor : AActor
{
	default SetReplicates(true);

	// Server WithValidation UFUNCTION whose companion parameters do not match.
	UFUNCTION(Server, WithValidation)
	void ServerBadValidateParams(int Value)
	{
	}

	// Illegal _Validate companion whose parameter type is FString instead of int.
	UFUNCTION()
	bool ServerBadValidateParams_Validate(FString Value)
	{
		return !Value.IsEmpty();
	}
}
/** @end */

/**
 * @begin with-validation-missing-companion
 * @summary WithValidation requires a matching _Validate companion UFUNCTION. Server ServerMissingValidate has no ServerMissingValidate_Validate. This file is the illegal program itself.
 */
UCLASS()
class ACoverageUFunctionMissingValidateActor : AActor
{
	default SetReplicates(true);

	// Illegal Server WithValidation UFUNCTION with no _Validate companion.
	UFUNCTION(Server, WithValidation)
	void ServerMissingValidate(int Value)
	{
	}
}
/** @end */

/**
 * @begin with-validation-non-bool-companion
 * @summary A WithValidation companion must return bool. ServerBadValidateReturn_Validate returns int. This file is the illegal program itself.
 */
UCLASS()
class ACoverageUFunctionBadValidateReturnActor : AActor
{
	default SetReplicates(true);

	// Server WithValidation UFUNCTION whose companion returns a non-bool.
	UFUNCTION(Server, WithValidation)
	void ServerBadValidateReturn(int Value)
	{
	}

	// Illegal _Validate companion that returns int instead of bool.
	UFUNCTION()
	int ServerBadValidateReturn_Validate(int Value)
	{
		return Value;
	}
}
/** @end */

/**
 * @begin with-validation-without-rpc-endpoint
 * @summary WithValidation requires Server or Client. ValidateOnly has the validation flag without an RPC endpoint. This file is the illegal program itself.
 */
UCLASS()
class ACoverageUFunctionValidationWithoutEndpointActor : AActor
{
	// Illegal WithValidation UFUNCTION with no Server or Client specifier.
	UFUNCTION(WithValidation)
	void ValidateOnly()
	{
	}
}
/** @end */
