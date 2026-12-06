/**
 * @version v1
 * @summary Hand-authored tooling corpus with @point and @range markers for Hover, Complete, SignatureHelp, and FindDefinition on valid and partially-incomplete code.
 * @topic Diagnostics
 * @topic DiagnosticsTooling
 *
 * valid-hover-and-definition
 * valid-member-completion-and-signature
 * partial-member-completion-after-dot
 * partial-signature-help-unclosed-call
 * partial-hover-before-syntax-error
 */
/**
 * @begin valid-hover-and-definition
 * @summary Valid code with @point and @range markers for Hover and FindDefinition on a struct type and method call.
 * @topic Diagnostics
 * @topic DiagnosticsTooling
 */
// expected-no-diagnostics
struct /** @range-begin def-weapon-struct */FWeaponSpec/** @range-end def-weapon-struct */
{
    int32 /** @range-begin def-damage-field */BaseDamage/** @range-end def-damage-field */ = 25;
}

int32 /** @range-begin def-calc-fn */CalculateWeaponDamage/** @range-end def-calc-fn */(const FWeaponSpec& Spec, int32 Multiplier)
{
    return Spec./** @point hover-field */BaseDamage * Multiplier;
}

int32 EvaluateLoadout()
{
    /** @point hover-type */FWeaponSpec Rifle;
    return /** @point goto-calc */CalculateWeaponDamage(Rifle, 3);
}
/** @end */
/**
 * @begin valid-member-completion-and-signature
 * @summary Valid code with @point markers inside a member access and inside a call argument list for completion and signature help.
 * @topic Diagnostics
 * @topic DiagnosticsTooling
 */
// expected-no-diagnostics
struct FInventorySlot
{
    int32 StackCount = 1;
    bool bLocked = false;

    int32 AddItems(int32 Delta, int32 MaxStack)
    {
        int32 Next = StackCount + Delta;
        return Next > MaxStack ? MaxStack : Next;
    }
}

int32 UpdateSlot(FInventorySlot& Slot)
{
    int32 Count = Slot./** @point complete-slot-member */StackCount;
    return Slot.AddItems(Count, /** @point sig-second-arg */16);
}
/** @end */
/**
 * @begin partial-member-completion-after-dot
 * @summary Partially-incomplete member expression with a trailing dot preserves type context for member completion while reporting syntax error.
 * @topic Diagnostics
 * @topic DiagnosticsTooling
 * @topic AS3131
 */
struct FTelemetryCursor
{
    int32 SampleCount = 0;
    float AverageLatencyMs = 0.0f;
}

void InspectTelemetry(const FTelemetryCursor& Cursor)
{
    int32 Captured = Cursor./** @point complete-after-dot */; // expected-error[AS3131] {{malformed member call}}
}
/** @end */
/**
 * @begin partial-signature-help-unclosed-call
 * @summary Unclosed call argument list retains active callee context for SignatureHelp at the cursor point.
 * @topic Diagnostics
 * @topic DiagnosticsTooling
 * @topic AS3123
 */
float /** @range-begin def-lerp-damage */ComputeFalloffDamage/** @range-end def-lerp-damage */(float BaseDamage, float Distance, float MaxRange)
{
    float Ratio = Distance / MaxRange;
    return BaseDamage * (1.0f - Ratio);
}

float PreviewFalloff(float Base)
{
    return ComputeFalloffDamage(Base, /** @point sig-partial-arg */ // expected-error[AS3123] {{malformed call argument}}
}
/** @end */
/**
 * @begin partial-hover-before-syntax-error
 * @summary Hover and FindDefinition on valid symbols earlier in the function remain available despite a trailing syntax error.
 * @topic Diagnostics
 * @topic DiagnosticsTooling
 * @topic AS3221
 */
struct /** @range-begin def-shield-state */FShieldState/** @range-end def-shield-state */
{
    float Integrity = 100.0f;
}

float ReadShieldBeforeBrokenTail(const FShieldState& Shield)
{
    float Current = /** @point hover-valid-shield */Shield.Integrity;
    float BrokenTail = Current + 1.0f // expected-error[AS3221] {{expected ';' after local declaration}}
    return BrokenTail;
}
/** @end */
