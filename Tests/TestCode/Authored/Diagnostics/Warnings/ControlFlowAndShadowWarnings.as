/**
 * @version v1
 * @summary Hand-authored control-flow, switch fallthrough, unused, uninitialized, and shadowed variable warnings.
 * @topic Diagnostics
 * @topic DiagnosticsWarnings
 *
 * unreachable-after-return
 * implicit-switch-fallthrough
 * unused-local-variable
 * shadowed-outer-variable
 * uninitialized-local-read
 * switch-missing-enum-cases
 * clean-control-flow-baseline
 */
/**
 * @begin unreachable-after-return
 * @summary A statement following a return produces static warning AS8001 while default mode remains clean.
 * @topic Diagnostics
 * @topic DiagnosticsWarnings
 * @topic AS8001
 */
// default-no-diagnostics
int32 ComputeClampedHealth(int32 CurrentHealth)
{
    return CurrentHealth;
    int32 DeadAdjustment = CurrentHealth + 5; // static-warning[AS8001] {{unreachable code after terminating statement}}
}
/** @end */
/**
 * @begin implicit-switch-fallthrough
 * @summary Falling through a non-empty switch case without break or fallthrough emits AS4203.
 * @topic Diagnostics
 * @topic DiagnosticsWarnings
 * @topic AS4203
 */
int32 MapTierReward(int32 Tier)
{
    int32 Reward = 0;
    switch (Tier)
    {
        case 1:
            Reward = 100; // expected-warning[AS4203] {{implicit case fallthrough}}
        case 2:
            Reward = 250;
            break;
        default:
            Reward = 10;
            break;
    }
    return Reward;
}
/** @end */
/**
 * @begin unused-local-variable
 * @summary Declaring a local variable that is never read emits AS4201 unused name warning.
 * @topic Diagnostics
 * @topic DiagnosticsWarnings
 * @topic AS4201
 */
int32 ComputeFinalScore(int32 BaseScore)
{
    int32 UnusedScratchMultiplier = 4; // expected-warning[AS4201] {{unused name}}
    return BaseScore + 10;
}
/** @end */
/**
 * @begin shadowed-outer-variable
 * @summary Declaring an inner block variable with the same name as an outer local emits AS4208 shadowed variable warning.
 * @topic Diagnostics
 * @topic DiagnosticsWarnings
 * @topic AS4208
 */
int32 AccumulateNestedDepth(bool bDeepMode)
{
    int32 Depth = 1;
    if (bDeepMode)
    {
        int32 Depth = 3; // expected-warning[AS4208] {{shadows another variable}}
        return Depth;
    }
    return Depth;
}
/** @end */
/**
 * @begin uninitialized-local-read
 * @summary Reading a local variable before assigning it emits AS4207 uninitialized local variable warning.
 * @topic Diagnostics
 * @topic DiagnosticsWarnings
 * @topic AS4207
 */
int32 ReadUnassignedBonus(bool bApplyBonus)
{
    int32 Bonus;
    if (bApplyBonus)
    {
        Bonus = 25;
    }
    return Bonus; // expected-warning[AS4207] {{may not be initialized}}
}
/** @end */
/**
 * @begin switch-missing-enum-cases
 * @summary Switching over an enum without covering every enumerator or providing default emits AS4206.
 * @topic Diagnostics
 * @topic DiagnosticsWarnings
 * @topic AS4206
 */
enum EQuestPhase
{
    NotStarted,
    Active,
    Completed
}

int32 EvaluateQuestWeight(EQuestPhase Phase)
{
    switch (Phase) // expected-warning[AS4206] {{Switch is missing cases}}
    {
        case EQuestPhase::NotStarted:
            return 0;
        case EQuestPhase::Active:
            return 1;
    }
    return -1;
}
/** @end */
/**
 * @begin clean-control-flow-baseline
 * @summary Well-structured switch and scoped locals produce no warnings or errors.
 * @topic Diagnostics
 * @topic DiagnosticsWarnings
 */
// expected-no-diagnostics
int32 EvaluateCleanDispatch(int32 Mode)
{
    int32 Result = 0;
    switch (Mode)
    {
        case 0:
            Result = 10;
            break;
        case 1:
            Result = 20;
            break;
        default:
            Result = 30;
            break;
    }
    return Result;
}
/** @end */
