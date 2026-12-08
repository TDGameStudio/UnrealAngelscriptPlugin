/**
 * @version v1
 * @summary Audits every live UAbilitySystemComponent in the current world for valid OwnerActor, AvatarActor, and replication mode configuration.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 * @topic Cap:GAS
 *
 * check-gas-act-ability-sys-registration-health
 */
/**
 * @begin check-gas-act-ability-sys-registration-health
 * @summary Scans all world actors owning a UAbilitySystemComponent to verify InitAbilityActorInfo health, non-null AvatarActor, and replication settings.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for GAS registration health audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray UninitializedASCs;
FJsonArray ReplicationWarnings;
int32 TotalASCs = 0;

for (int32 i = 0; i < AllActors.Num(); ++i)
{
	AActor Actor = AllActors[i];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UAbilitySystemComponent> Comps;
	Actor.GetComponentsByClass(Comps);
	for (int32 c = 0; c < Comps.Num(); ++c)
	{
		UAbilitySystemComponent ASC = Comps[c];
		if (ASC == nullptr)
		{
			continue;
		}

		TotalASCs++;
		AActor OwnerActor = ASC.GetOwnerActor();
		AActor AvatarActor = ASC.GetAvatarActor();

		if (OwnerActor == nullptr || AvatarActor == nullptr)
		{
			FJsonObject Issue;
			Issue.SetStringField("hostActor", Actor.GetActorNameOrLabel());
			Issue.SetStringField("ownerActor", OwnerActor != nullptr ? OwnerActor.GetActorNameOrLabel() : "None");
			Issue.SetStringField("avatarActor", AvatarActor != nullptr ? AvatarActor.GetActorNameOrLabel() : "None");
			UninitializedASCs.AddObject(Issue);
		}

		bool bIsPlayerState = Actor.IsA(APlayerState::StaticClass());
		EGameplayEffectReplicationMode RepMode = GASDebug::GetReplicationMode(ASC);
		if (bIsPlayerState && RepMode == EGameplayEffectReplicationMode::Minimal)
		{
			FJsonObject RepWarn;
			RepWarn.SetStringField("hostActor", Actor.GetActorNameOrLabel());
			RepWarn.SetStringField("issue", "PlayerStateASCUsingMinimalReplicationMode");
			ReplicationWarnings.AddObject(RepWarn);
		}
		else if (!bIsPlayerState && Actor.IsA(APawn::StaticClass()) && RepMode == EGameplayEffectReplicationMode::Full)
		{
			FJsonObject RepWarn;
			RepWarn.SetStringField("hostActor", Actor.GetActorNameOrLabel());
			RepWarn.SetStringField("issue", "AIPawnASCUsingFullReplicationMode");
			ReplicationWarnings.AddObject(RepWarn);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("totalASCs", TotalASCs);
Report.SetNumberField("uninitializedCount", UninitializedASCs.Num());
Report.SetNumberField("replicationWarningCount", ReplicationWarnings.Num());
Report.SetArrayField("uninitializedASCs", UninitializedASCs);
Report.SetArrayField("replicationWarnings", ReplicationWarnings);

UE_LOGFMT(LogAngelscript, Log, "GAS registration audit in {}: {} ASCs inspected; {} missing Owner/Avatar, {} replication mode warnings.", World.GetName(), TotalASCs, UninitializedASCs.Num(), ReplicationWarnings.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
