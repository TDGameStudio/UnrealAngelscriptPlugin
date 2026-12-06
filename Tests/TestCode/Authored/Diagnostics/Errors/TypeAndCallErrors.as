/**
 * @version v1
 * @summary Hand-authored semantic type mismatch, unresolved symbol, call resolution, and arity error diagnostics.
 * @topic Diagnostics
 * @topic DiagnosticsErrors
 *
 * incompatible-assignment
 * incompatible-return-value
 * incompatible-local-initializer
 * unresolved-reference
 * unknown-type-declaration
 * unresolved-call-arity
 * generic-arity-mismatch
 */
/**
 * @begin incompatible-assignment
 * @summary Assigning a string value to an integer variable emits AS4420 incompatible assignment.
 * @topic Diagnostics
 * @topic DiagnosticsErrors
 * @topic AS4420
 */
void AssignWrongType()
{
    int32 Score = 10;
    Score = "invalid-score"; // expected-error[AS4420] {{incompatible assignment}}
}
/** @end */
/**
 * @begin incompatible-return-value
 * @summary Returning a string literal from a function returning int32 emits AS4421 incompatible return value.
 * @topic Diagnostics
 * @topic DiagnosticsErrors
 * @topic AS4421
 */
int32 ComputeBonusRank(int32 Level)
{
    if (Level > 5)
    {
        return "legendary"; // expected-error[AS4421] {{incompatible return value}}
    }
    return Level * 2;
}
/** @end */
/**
 * @begin incompatible-local-initializer
 * @summary Initializing a boolean local with an incompatible struct value emits AS4422 incompatible local initializer.
 * @topic Diagnostics
 * @topic DiagnosticsErrors
 * @topic AS4422
 */
struct FDamagePacket
{
    float Amount = 0.0f;
}

void ValidateDamageFlag()
{
    FDamagePacket Packet;
    bool bIsCritical = Packet; // expected-error[AS4422] {{incompatible local initializer}}
}
/** @end */
/**
 * @begin unresolved-reference
 * @summary Referencing an undeclared identifier emits AS4003 unresolved reference.
 * @topic Diagnostics
 * @topic DiagnosticsErrors
 * @topic AS4003
 */
int32 AccumulateEnergy(int32 BaseEnergy)
{
    return BaseEnergy + MissingEnergyBonus; // expected-error[AS4003] {{unresolved reference}}
}
/** @end */
/**
 * @begin unknown-type-declaration
 * @summary Declaring a variable with an unknown type name emits AS4004 unknown type.
 * @topic Diagnostics
 * @topic DiagnosticsErrors
 * @topic AS4004
 */
void SpawnUnknownEntity()
{
    FNonExistentInventoryItem PendingItem; // expected-error[AS4004] {{unknown type}}
}
/** @end */
/**
 * @begin unresolved-call-arity
 * @summary Calling a function with the wrong number of arguments emits AS4424 unresolved call.
 * @topic Diagnostics
 * @topic DiagnosticsErrors
 * @topic AS4424
 */
float BlendWeights(float Alpha, float Beta)
{
    return (Alpha + Beta) * 0.5f;
}

float InvokeWithWrongArity()
{
    return BlendWeights(1.0f, 2.0f, 3.0f); // expected-error[AS4424] {{unresolved call}}
}
/** @end */
/**
 * @begin generic-arity-mismatch
 * @summary Instantiating a generic container with too many type arguments emits AS4008 generic arity mismatch.
 * @topic Diagnostics
 * @topic DiagnosticsErrors
 * @topic AS4008
 */
void ConstructBadArrayArity()
{
    TArray<int32, float> BadContainer; // expected-error[AS4008] {{generic argument count does not match}}
}
/** @end */
