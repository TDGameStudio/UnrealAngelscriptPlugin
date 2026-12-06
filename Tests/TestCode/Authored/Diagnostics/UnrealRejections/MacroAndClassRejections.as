/**
 * @version v1
 * @summary Hand-authored Unreal macro and class compile rejection diagnostics covering invalid UCLASS, USTRUCT, UPROPERTY, and UFUNCTION usage.
 * @topic Diagnostics
 * @topic DiagnosticsUnrealRejections
 *
 * uproperty-without-declaration
 * ufunction-missing-parentheses
 * uproperty-malformed-payload
 * uclass-multiple-object-bases
 * ustruct-invalid-object-base
 * uproperty-invalid-function-target
 * valid-unreal-macro-baseline
 */
/**
 * @begin uproperty-without-declaration
 * @summary Placing UPROPERTY() without a following member declaration emits AS3102 annotation requires a declaration.
 * @topic Diagnostics
 * @topic DiagnosticsUnrealRejections
 * @topic AS3102
 */
class UOrphanPropertyActor : AActor
{
    UPROPERTY() // expected-error[AS3102] {{annotation requires a declaration}}
}
/** @end */
/**
 * @begin ufunction-missing-parentheses
 * @summary Omitting parentheses on UFUNCTION emits AS3103 annotation requires parentheses.
 * @topic Diagnostics
 * @topic DiagnosticsUnrealRejections
 * @topic AS3103
 */
class UMissingParenActor : AActor
{
    UFUNCTION // expected-error[AS3103] {{annotation requires parentheses}}
    void HandleTrigger() {}
}
/** @end */
/**
 * @begin uproperty-malformed-payload
 * @summary Passing an unclosed or malformed specifier list to UPROPERTY emits AS3121 malformed annotation payload.
 * @topic Diagnostics
 * @topic DiagnosticsUnrealRejections
 * @topic AS3121
 */
class UMalformedMacroActor : AActor
{
    UPROPERTY(EditAnywhere, Category = ) // expected-error[AS3121] {{malformed annotation payload}}
    int32 Health = 100;
}
/** @end */
/**
 * @begin uclass-multiple-object-bases
 * @summary Inheriting a script UCLASS from two object base classes emits AS4410 multiple object bases.
 * @topic Diagnostics
 * @topic DiagnosticsUnrealRejections
 * @topic AS4410
 */
class UDualBaseActor : AActor, UActorComponent // expected-error[AS4410] {{multiple object bases}}
{
    UPROPERTY()
    int32 Priority = 1;
}
/** @end */
/**
 * @begin ustruct-invalid-object-base
 * @summary Inheriting a USTRUCT from an AActor class emits AS4409 invalid base type.
 * @topic Diagnostics
 * @topic DiagnosticsUnrealRejections
 * @topic AS4409
 */
struct FInvalidStructBase : AActor // expected-error[AS4409] {{invalid base type}}
{
    UPROPERTY()
    float Weight = 1.0f;
}
/** @end */
/**
 * @begin uproperty-invalid-function-target
 * @summary Attaching UPROPERTY() to a member function emits AS3007 invalid annotation.
 * @topic Diagnostics
 * @topic DiagnosticsUnrealRejections
 * @topic AS3007
 */
class UPropertyOnMethodActor : AActor
{
    UPROPERTY() // expected-error[AS3007] {{invalid annotation}}
    void RefreshState() {}
}
/** @end */
/**
 * @begin valid-unreal-macro-baseline
 * @summary Valid USTRUCT, UCLASS, UPROPERTY, and UFUNCTION declarations compile without diagnostics.
 * @topic Diagnostics
 * @topic DiagnosticsUnrealRejections
 */
// expected-no-diagnostics
struct FCombatStats
{
    UPROPERTY()
    float MaxHealth = 100.0f;
}

class UValidCombatActor : AActor
{
    UPROPERTY(EditAnywhere, Category = "Combat")
    FCombatStats Stats;

    UFUNCTION(BlueprintCallable)
    float GetMaxHealth() const
    {
        return Stats.MaxHealth;
    }
}
/** @end */
