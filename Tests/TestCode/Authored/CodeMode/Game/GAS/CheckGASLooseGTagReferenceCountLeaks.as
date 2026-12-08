/**
 * @version v1
 * @summary Audits loose GameplayTag reference counts on UAbilitySystemComponents to detect leaked AddLooseGameplayTag stacks.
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
 * check-gas-loose-g-tag-reference-count-leaks
 */
/**
 * @begin check-gas-loose-g-tag-reference-count-leaks
 * @summary Inspects FGameplayTagCountContainer loose tag counts across live ASCs to flag excessive refcount stacking or negative counts.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for GAS loose tag refcount audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray SuspectedLeaks;
int32 InspectedASCs = 0;
int32 TotalLooseTagEntries = 0;
int32 SuspiciousStackThreshold = 10;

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

		InspectedASCs++;
		TArray<FName> TagNames;
		TArray<int32> ExplicitCounts;
		TArray<int32> ReplicatedCounts;
		GASDebug::DumpLooseGameplayTagCounts(ASC, TagNames, ExplicitCounts, ReplicatedCounts);

		for (int32 t = 0; t < TagNames.Num(); ++t)
		{
			TotalLooseTagEntries++;
			int32 ExpCount = ExplicitCounts[t];
			int32 RepCount = ReplicatedCounts[t];
			if (ExpCount >= SuspiciousStackThreshold || ExpCount < 0 || RepCount < 0)
			{
				FJsonObject Leak;
				Leak.SetStringField("actor", Actor.GetActorNameOrLabel());
				Leak.SetStringField("tag", TagNames[t].ToString());
				Leak.SetNumberField("explicitCount", ExpCount);
				Leak.SetNumberField("replicatedCount", RepCount);
				SuspectedLeaks.AddObject(Leak);
			}
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("inspectedASCs", InspectedASCs);
Report.SetNumberField("totalLooseTagEntries", TotalLooseTagEntries);
Report.SetNumberField("suspiciousStackThreshold", SuspiciousStackThreshold);
Report.SetNumberField("suspectedLeakCount", SuspectedLeaks.Num());
Report.SetArrayField("suspectedLeaks", SuspectedLeaks);

UE_LOGFMT(LogAngelscript, Log, "GAS loose tag refcount audit in {}: {} loose tags across {} ASCs; {} suspected leaks (>= {} or negative).", World.GetName(), TotalLooseTagEntries, InspectedASCs, SuspectedLeaks.Num(), SuspiciousStackThreshold);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
