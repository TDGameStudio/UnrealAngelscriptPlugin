/**
 * @summary Migrated Definitions UInterfaceCompileFail scenarios (13 cases).
 * @topic Unreal, Definitions, GameTest, CompileFail
 */

/**
 * @begin generated-body-inside-interface-rejected
 * @summary GENERATED_BODY inside a script interface is rejected. The C++ macro is not a legal AngelScript declaration, so this isolated program must fail to compile. Do not rewrite the interface as a class or drop GENERATED_BODY.
 */
interface ICoverageUnsupportedGeneratedBodyInterface
{
	// The C++ GENERATED_BODY macro whose presence inside a script interface is illegal.
	GENERATED_BODY()
}
/** @end */

/**
 * @begin macros-script-interface-keyword-rejected
 * @summary A bare script interface keyword is rejected in the Macros coverage block. This isolated program is ICoverageMacrosScriptInterface. Do not rewrite the interface as a class.
 * @topic Deferred
 */
interface ICoverageMacrosScriptInterface
{
	// A method declaration inside the unsupported script interface.
	void Execute();
}
/** @end */

/**
 * @begin macros-u-function-inside-script-interface-rejected
 * @summary A UFUNCTION inside a script interface is rejected in the Macros coverage block. The interface keyword itself is unsupported. Do not rewrite the interface as a class or drop the UFUNCTION.
 * @topic Deferred
 */
interface ICoverageMacrosInterfaceFunction
{
	// A reflected method whose UFUNCTION annotation sits inside a script interface.
	UFUNCTION(BlueprintCallable)
	void Execute();
}
/** @end */

/**
 * @begin macros-u-interface-blueprintable-rejected
 * @summary UINTERFACE(Blueprintable) on a script interface is rejected in the Macros coverage block. The specifier list is parsed as a call. Do not drop Blueprintable or rewrite the interface as a class.
 */
UINTERFACE(Blueprintable)
interface ICoverageMacrosBlueprintableInterface
{
	// A method declaration inside the unsupported Blueprintable interface.
	void Execute();
}
/** @end */

/**
 * @begin macros-u-interface-blueprint-type-rejected
 * @summary UINTERFACE(BlueprintType) on a script interface is rejected in the Macros coverage block. The specifier list is parsed as a call. Do not drop BlueprintType or rewrite the interface as a class.
 */
UINTERFACE(BlueprintType)
interface ICoverageMacrosBlueprintTypeInterface
{
	// A method declaration inside the unsupported BlueprintType interface.
	void Execute();
}
/** @end */

/**
 * @begin script-interface-keyword-rejected
 * @summary The script interface keyword is rejected on this AS 2.33 fork. This is the UInterface coverage program for ICoverageUnsupportedInterface. Do not rewrite it as a class.
 * @topic Deferred
 */
interface ICoverageUnsupportedInterface
{
	// A method declaration inside the unsupported script interface.
	void Execute();
}
/** @end */

/**
 * @begin script-interface-methods-rejected
 * @summary Pure, default, and UFUNCTION methods on a script interface are rejected. Keep all three forms; stripping any of them would change the boundary.
 * @topic Deferred
 */
interface ICoverageUnsupportedMethodInterface
{
	// A pure method declaration inside the unsupported script interface.
	void PureMethod();

	// A defaulted method whose body sits inside the unsupported script interface.
	void DefaultMethod()
	{
	}

	// A reflected method whose UFUNCTION annotation sits inside the unsupported interface.
	UFUNCTION()
	void ReflectedMethod();
}
/** @end */

/**
 * @begin t-script-interface-array-rejected
 * @summary TArray of TScriptInterface is an explicit unsupported container boundary. Do not add an interface declaration that would change the diagnostic.
 */
UCLASS()
class ACoverageUnsupportedTScriptInterfaceArrayActor : AActor
{
	UPROPERTY()
	TArray<TScriptInterface<ICoverageUnsupportedInterface>> InterfaceRefs;
}
/** @end */

/**
 * @begin t-script-interface-type-rejected
 * @summary A TScriptInterface property type is rejected without script interfaces. Do not add an interface declaration that would change the diagnostic.
 */
UCLASS()
class ACoverageUnsupportedTScriptInterfaceActor : AActor
{
	UPROPERTY()
	TScriptInterface<ICoverageUnsupportedInterface> InterfaceRef;
}
/** @end */

/**
 * @begin u-interface-blueprintable-specifier-rejected
 * @summary UINTERFACE(Blueprintable) on a script interface is rejected by the UInterface coverage matrix. The specifier list is parsed as a call. Do not drop Blueprintable or rewrite the interface as a class.
 */
UINTERFACE(Blueprintable)
interface ICoverageUnsupportedBlueprintableInterface
{
	// A method declaration inside the unsupported Blueprintable interface.
	void Execute();
}
/** @end */

/**
 * @begin u-interface-macro-declaration-rejected
 * @summary A UINTERFACE() script declaration is rejected. The empty specifier list is parsed as a call, so compilation stops on the opening parenthesis. This is the Macros coverage program for ICoverageMacrosUnsupportedUInterface.
 */
UINTERFACE()
interface ICoverageMacrosUnsupportedUInterface
{
	// A method declaration inside the unsupported UINTERFACE() script interface.
	void Execute();
}
/** @end */

/**
 * @begin u-interface-macro-declaration-rejected-r01967
 * @summary A UINTERFACE() script declaration is rejected by the UInterface coverage matrix. The empty specifier list is parsed as a call. This is the program for ICoverageUnsupportedUInterface. Do not rewrite it as a class.
 */
UINTERFACE()
interface ICoverageUnsupportedUInterface
{
	// A method declaration inside the unsupported UINTERFACE() script interface.
	void Execute();
}
/** @end */

/**
 * @begin u-interface-specifier-declaration-rejected
 * @summary UINTERFACE(BlueprintType) plus a UFUNCTION method is rejected. The specifier list is parsed as a call, so compilation stops on the opening parenthesis. Do not drop BlueprintType or the UFUNCTION.
 */
UINTERFACE(BlueprintType)
interface ICoverageUnsupportedBlueprintTypeInterface
{
	// A reflected getter whose UFUNCTION annotation sits inside the unsupported interface.
	UFUNCTION(BlueprintCallable)
	int GetValue();
}
/** @end */
