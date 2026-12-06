/**
 * @version v1
 * @summary Hand-authored static analysis and AI code audit corpus covering AS8001-AS8006 plus AS4201, AS4204, and AS4205 with positive and negative cases.
 * @topic Diagnostics
 * @topic DiagnosticsStaticChecks
 *
 * unreachable-statement-positive
 * unreachable-statement-negative
 * empty-control-flow-positive
 * empty-control-flow-negative
 * constant-branch-positive
 * constant-branch-negative
 * unchecked-cast-positive
 * unchecked-cast-negative
 * large-value-param-positive
 * large-value-param-negative
 * expensive-call-in-tick-positive
 * expensive-call-in-tick-negative
 * unused-deprecated-nodiscard-positive
 * unused-deprecated-nodiscard-negative
 */
/**
 * @begin unreachable-statement-positive
 * @summary Code after an unconditional return triggers AS8001 static warning.
 * @topic Diagnostics
 * @topic DiagnosticsStaticChecks
 * @topic AS8001
 */
// default-no-diagnostics
int32 EarlyReturnWithDeadTail(int32 Value)
{
    return Value * 2;
    int32 NeverReached = Value + 1; // static-warning[AS8001] {{unreachable code after terminating statement}}
}
/** @end */
/**
 * @begin unreachable-statement-negative
 * @summary Conditional early return followed by reachable fallback triggers no AS8001 warning.
 * @topic Diagnostics
 * @topic DiagnosticsStaticChecks
 */
// expected-no-diagnostics
int32 ConditionalEarlyReturn(int32 Value)
{
    if (Value <= 0)
    {
        return 0;
    }
    return Value * 2;
}
/** @end */
/**
 * @begin empty-control-flow-positive
 * @summary An if statement with an empty semicolon body triggers AS8002 static warning.
 * @topic Diagnostics
 * @topic DiagnosticsStaticChecks
 * @topic AS8002
 */
// default-no-diagnostics
void CheckEmptyIfBody(bool bShouldRun)
{
    if (bShouldRun); // static-warning[AS8002] {{empty 'if' statement body}}
}
/** @end */
/**
 * @begin empty-control-flow-negative
 * @summary An if statement with a real body statement triggers no AS8002 warning.
 * @topic Diagnostics
 * @topic DiagnosticsStaticChecks
 */
// expected-no-diagnostics
int32 CheckNonEmptyIfBody(bool bShouldRun)
{
    int32 Steps = 0;
    if (bShouldRun)
    {
        Steps = 1;
    }
    return Steps;
}
/** @end */
/**
 * @begin constant-branch-positive
 * @summary An if condition that is a constant boolean literal triggers AS8003 static warning.
 * @topic Diagnostics
 * @topic DiagnosticsStaticChecks
 * @topic AS8003
 */
// default-no-diagnostics
int32 EvaluateConstantIf()
{
    if (true) // static-warning[AS8003] {{condition in 'if' is always true}}
    {
        return 1;
    }
    return 0;
}
/** @end */
/**
 * @begin constant-branch-negative
 * @summary An if condition driven by a runtime parameter triggers no AS8003 warning.
 * @topic Diagnostics
 * @topic DiagnosticsStaticChecks
 */
// expected-no-diagnostics
int32 EvaluateRuntimeIf(bool bActive)
{
    if (bActive)
    {
        return 1;
    }
    return 0;
}
/** @end */
/**
 * @begin unchecked-cast-positive
 * @summary Dereferencing Cast<T> directly without a null check triggers AS8004 static warning.
 * @topic Diagnostics
 * @topic DiagnosticsStaticChecks
 * @topic AS8004
 */
// default-no-diagnostics
class FBasePayload
{
    int32 Kind = 0;
}

class FDerivedPayload : FBasePayload
{
    int32 Priority = 5;
}

int32 ReadUncheckedCastPriority(FBasePayload Payload)
{
    return Cast<FDerivedPayload>(Payload).Priority; // static-warning[AS8004] {{may be null; check before dereferencing}}
}
/** @end */
/**
 * @begin unchecked-cast-negative
 * @summary Checking Cast<T> result against nullptr before dereferencing triggers no AS8004 warning.
 * @topic Diagnostics
 * @topic DiagnosticsStaticChecks
 */
// expected-no-diagnostics
class FSafeBasePayload
{
    int32 Kind = 0;
}

class FSafeDerivedPayload : FSafeBasePayload
{
    int32 Priority = 5;
}

int32 ReadCheckedCastPriority(FSafeBasePayload Payload)
{
    FSafeDerivedPayload Derived = Cast<FSafeDerivedPayload>(Payload);
    if (Derived != nullptr)
    {
        return Derived.Priority;
    }
    return 0;
}
/** @end */
/**
 * @begin large-value-param-positive
 * @summary Passing FTransform by value triggers AS8005 static performance warning.
 * @topic Diagnostics
 * @topic DiagnosticsStaticChecks
 * @topic AS8005
 */
// default-no-diagnostics
void ApplyWorldTransform(FTransform TargetTransform) // static-warning[AS8005] {{is passed by value; consider 'const FTransform&'}}
{
    FVector Origin = TargetTransform.GetLocation();
    float Distance = Origin.X;
}
/** @end */
/**
 * @begin large-value-param-negative
 * @summary Passing FTransform by const reference triggers no AS8005 warning.
 * @topic Diagnostics
 * @topic DiagnosticsStaticChecks
 */
// expected-no-diagnostics
float ReadWorldTransformX(const FTransform& TargetTransform)
{
    return TargetTransform.GetLocation().X;
}
/** @end */
/**
 * @begin expensive-call-in-tick-positive
 * @summary Calling GetAllActorsOfClass inside Tick triggers AS8006 static Unreal warning.
 * @topic Diagnostics
 * @topic DiagnosticsStaticChecks
 * @topic AS8006
 */
// default-no-diagnostics
void GetAllActorsOfClass() {}

void Tick(float DeltaSeconds)
{
    if (DeltaSeconds > 0.0f)
    {
        GetAllActorsOfClass(); // static-warning[AS8006] {{potentially expensive call 'GetAllActorsOfClass' inside 'Tick'}}
    }
}
/** @end */
/**
 * @begin expensive-call-in-tick-negative
 * @summary Calling GetAllActorsOfClass inside BeginPlay instead of Tick triggers no AS8006 warning.
 * @topic Diagnostics
 * @topic DiagnosticsStaticChecks
 */
// expected-no-diagnostics
void GetAllActorsOfClass() {}

void BeginPlay()
{
    GetAllActorsOfClass();
}
/** @end */
/**
 * @begin unused-deprecated-nodiscard-positive
 * @summary Unused local, deprecated function call, and ignored nodiscard return emit AS4201, AS4204, and AS4205.
 * @topic Diagnostics
 * @topic DiagnosticsStaticChecks
 * @topic AS4201
 * @topic AS4204
 * @topic AS4205
 */
[Deprecated]
void LegacySyncInventory() {}

[NoDiscard]
int32 ComputeChecksum(int32 Seed)
{
    return Seed ^ 0x5A5A;
}

void AuditCodeHygiene(int32 InputSeed)
{
    int32 UnusedTelemetryTag = 7; // expected-warning[AS4201] {{unused name}}
    LegacySyncInventory(); // expected-warning[AS4204] {{deprecated function call}}
    ComputeChecksum(InputSeed); // expected-warning[AS4205] {{nodiscard call result unused}}
}
/** @end */
/**
 * @begin unused-deprecated-nodiscard-negative
 * @summary Consuming the nodiscard return value and avoiding deprecated calls or unused locals produces no warnings.
 * @topic Diagnostics
 * @topic DiagnosticsStaticChecks
 */
// expected-no-diagnostics
[NoDiscard]
int32 ComputeCleanChecksum(int32 Seed)
{
    return Seed ^ 0x5A5A;
}

int32 RunCleanHygiene(int32 InputSeed)
{
    int32 Checksum = ComputeCleanChecksum(InputSeed);
    return Checksum;
}
/** @end */
