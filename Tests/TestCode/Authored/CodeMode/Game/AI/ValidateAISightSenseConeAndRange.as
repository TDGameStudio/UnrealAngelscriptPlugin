/**
 * @version v1
 * @summary Validates AI sight sense configurations for inverted LoseSightRadius, zero vision cone angles, or missing affiliation flags.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * validate-ai-sight-sense-cone-and-range
 */
/**
 * @begin validate-ai-sight-sense-cone-and-range
 * @summary Inspects UAISenseConfig_Sight parameters on every UAIPerceptionComponent via PerceptionDebug::GetSightConfig.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for AI sight sense config validation.");
}

TArray<AAIController> Controllers;
GetAllActorsOfClass(Controllers);

FJsonArray InvalidSightConfigs;
int32 SightComponentsChecked = 0;

for (int32 Index = 0; Index < Controllers.Num(); ++Index)
{
	AAIController AI = Controllers[Index];
	if (AI == nullptr)
	{
		continue;
	}

	UAIPerceptionComponent Perception = AI.GetAIPerceptionComponent();
	if (Perception == nullptr)
	{
		continue;
	}

	FAISightConfigSnapshot Sight = PerceptionDebug::GetSightConfig(Perception);
	if (!Sight.bHasSightSense)
	{
		continue;
	}

	SightComponentsChecked += 1;
	bool bInvertedLoseRadius = (Sight.LoseSightRadius < Sight.SightRadius);
	bool bBlindCone = (Sight.PeripheralVisionHalfAngleDegrees <= 1.0f || Sight.SightRadius <= 10.0f);
	bool bDetectsNothing = (!Sight.bDetectEnemies && !Sight.bDetectNeutrals && !Sight.bDetectFriendlies);

	if (bInvertedLoseRadius || bBlindCone || bDetectsNothing)
	{
		FJsonObject Issue;
		Issue.SetStringField("controller", AI.GetActorNameOrLabel());
		Issue.SetNumberField("sightRadius", Sight.SightRadius);
		Issue.SetNumberField("loseSightRadius", Sight.LoseSightRadius);
		Issue.SetNumberField("halfAngleDeg", Sight.PeripheralVisionHalfAngleDegrees);
		Issue.SetBoolField("invertedLoseRadius", bInvertedLoseRadius);
		Issue.SetBoolField("blindCone", bBlindCone);
		Issue.SetBoolField("detectsNothing", bDetectsNothing);
		InvalidSightConfigs.AddObject(Issue);
		UE_LOGFMT(LogAngelscript, Warning, "Invalid SightConfig on {} (R={}, LoseR={}, Angle={}).", AI.GetActorNameOrLabel(), Sight.SightRadius, Sight.LoseSightRadius, Sight.PeripheralVisionHalfAngleDegrees);
	}
}

FJsonObject Report;
Report.SetNumberField("sightComponentsChecked", SightComponentsChecked);
Report.SetNumberField("invalidSightConfigCount", InvalidSightConfigs.Num());
Report.SetArrayField("invalidSightConfigs", InvalidSightConfigs);

UE_LOGFMT(LogAngelscript, Log, "AI Sight config validation: {} misconfigured sight senses out of {}.", InvalidSightConfigs.Num(), SightComponentsChecked);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
