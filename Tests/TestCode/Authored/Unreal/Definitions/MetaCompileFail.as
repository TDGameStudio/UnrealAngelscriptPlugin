/**
 * @summary Migrated Definitions MetaCompileFail scenarios (10 cases).
 * @topic Unreal, Definitions, GameTest, CompileFail
 */

/**
 * @begin fatal-function-unsupported
 * @summary Fatal is native crash logging rather than a script helper, so this program is rejected. C++ compiles it as the module ASCoverageLogging_FatalFunctionUnsupported and expects the diagnostic to name Fatal. Do not replace.
 */
// The isolated failing program: Fatal has no script-facing signature.
void TryNativeFatalVerbosity()
{
	Fatal("Coverage fatal");
}
/** @end */

/**
 * @begin generated-body-inside-interface-rejected
 * @summary GENERATED_BODY is a UHT spelling and is not valid inside a script interface, so this program is rejected. Isolate the failing construct; do not drop GENERATED_BODY().
 */
// The isolated failing program: GENERATED_BODY is not legal on a script interface.
interface ICoverageMacrosUnsupportedGeneratedBodyInterface
{
	// The isolated failing construct: GENERATED_BODY is UHT-only.
	GENERATED_BODY()
}
/** @end */

/**
 * @begin getter-needs-blueprint-pure
 * @summary A BlueprintGetter must be BlueprintPure, so this program is rejected. C++ compiles the module Tests.Compiler.PropertyCallbackValidation.GetterNeedsBlueprintPure and expects "needs to be marked as BlueprintPure." Do not.
 */
UCLASS()
class UPropertyCallbackCarrier : UObject
{
	UPROPERTY(BlueprintGetter=GetTrackedValue)
	int TrackedValue;

	// The isolated failing program: GetTrackedValue is not BlueprintPure.
	UFUNCTION()
	int GetTrackedValue() const
	{
		return TrackedValue;
	}
}
/** @end */

/**
 * @begin invalid-attach-parent-fails-closed
 * @summary A DefaultComponent Attach parent must exist, so attaching Billboard to the missing MissingParent name is rejected. Isolate this failing program; do not add MissingParent.
 * @topic Deferred
 */
UCLASS()
class UComponentInvalidAttachParentRoot : USceneComponent
{
}

// The isolated failing program: Billboard attaches to MissingParent, which is not declared.
UCLASS()
class AComponentInvalidAttachParent : AActor
{
	UPROPERTY(DefaultComponent, RootComponent)
	UComponentInvalidAttachParentRoot RootScene;

	UPROPERTY(DefaultComponent, Attach = MissingParent)
	UBillboardComponent Billboard;
}
/** @end */

/**
 * @begin rep-notify-too-many-args
 * @summary A ReplicatedUsing OnRep callback may not take two arguments, so this program is rejected. C++ compiles the module Tests.Compiler.PropertyCallbackValidation.RepNotifyTooManyArgs and expects "can not have more than 1.
 * @topic Deferred
 */
UCLASS()
class UPropertyCallbackCarrier : UObject
{
	UPROPERTY(ReplicatedUsing=OnRep_TrackedValue)
	int TrackedValue;

	// The isolated failing program: OnRep_TrackedValue takes two arguments.
	UFUNCTION()
	void OnRep_TrackedValue(int OldValue, int NewValue)
	{
	}
}
/** @end */

/**
 * @begin setter-type-mismatch
 * @summary A BlueprintSetter argument type must match the property, so this program is rejected. C++ compiles the module Tests.Compiler.PropertyCallbackValidation.SetterTypeMismatch and expects the setter to take float while the.
 */
UCLASS()
class UPropertyCallbackCarrier : UObject
{
	UPROPERTY(BlueprintSetter=SetTrackedValue)
	int TrackedValue;

	// The isolated failing program: SetTrackedValue takes float for an int property.
	UFUNCTION()
	void SetTrackedValue(float Value)
	{
	}
}
/** @end */

/**
 * @begin ue-log-macro-unsupported
 * @summary Native UE_LOG is not an AngelScript API, so this program is rejected. C++ compiles it as the module ASCoverageLogging_UELogMacroUnsupported and expects fragments naming LogTemp, Verbose and TEXT.
 * @topic Deferred
 */
// The isolated failing program: UE_LOG has no script-facing signature.
void TryNativeUELogMacro()
{
	UE_LOG(LogTemp, Verbose, TEXT("Coverage verbose"));
}
/** @end */

/**
 * @begin u-param-modifiers
 * @summary UPARAM is a C++ UHT spelling, not a script UFUNCTION parameter modifier, so this program is rejected. Isolate the failing construct; do not strip UPARAM to make it compile.
 */
UCLASS()
class ACoverageMacrosUParamActor : AActor
{
	// The isolated failing program: UPARAM is not legal on script parameters.
	UFUNCTION(BlueprintCallable, Category="Testing")
	void ProcessValue(
		UPARAM(DisplayName="Input Number") int InValue,
		UPARAM(DisplayName="Result", ref) int&out OutResult)
	{
	}
}
/** @end */

/**
 * @begin verbose-functions-unsupported
 * @summary Verbose and VeryVerbose are native log levels rather than script helpers, so this program is rejected. C++ compiles it as the module ASCoverageLogging_VerboseFunctionsUnsupported and expects the diagnostic to name.
 */
// The isolated failing program: Verbose and VeryVerbose have no script-facing signatures.
void TryNativeVerboseVerbosity()
{
	Verbose("Coverage verbose");
	VeryVerbose("Coverage very verbose");
}
/** @end */

/**
 * @begin with-editor-macro-name-rejected
 * @summary WITH_EDITOR is not a valid AngelScript preprocessor condition, so this program is rejected. Isolate the failing construct; do not rewrite as #if EDITOR.
 */
// The rejected condition: WITH_EDITOR is not a registered flag.
#if WITH_EDITOR
/*
 * The function guarded by the unregistered macro. It never runs, since the
 * condition itself is rejected.
 */
int EditorOnlyValue()
{
	return 1;
}
#endif
/** @end */
