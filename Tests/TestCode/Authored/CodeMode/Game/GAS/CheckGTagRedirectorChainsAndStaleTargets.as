/**
 * @version v1
 * @summary Audits GameplayTag redirect tables in UGameplayTagsManager for chained redirects, circular loops, and stale unregistered targets.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:GameplayTags
 *
 * check-g-tag-redirector-chains-and-stale-targets
 */
/**
 * @begin check-g-tag-redirector-chains-and-stale-targets
 * @summary Inspects registered GameplayTag redirects to detect multi-hop redirect chains, cycles, and redirects pointing to nonexistent tags.
 * @topic CodeMode
 */
TArray<FName> OldTags;
TArray<FName> NewTags;
GameplayTagsDebug::GetAllTagRedirects(OldTags, NewTags);

UGameplayTagsManager TagsManager = UGameplayTagsManager::Get();
TMap<FName, FName> RedirectMap;
for (int32 i = 0; i < OldTags.Num() && i < NewTags.Num(); ++i)
{
	RedirectMap.Add(OldTags[i], NewTags[i]);
}

FJsonArray StaleRedirects;
FJsonArray ChainedRedirects;
FJsonArray CircularRedirects;

for (auto& __Pair : RedirectMap)
{
	auto OldTag = __Pair.Key;
	auto TargetTag = __Pair.Value;
	if (RedirectMap.Contains(TargetTag))
	{
		FName Walk = TargetTag;
		TSet<FName> Visited;
		Visited.Add(OldTag);
		int32 Hops = 1;
		bool bCycle = false;

		while (RedirectMap.Contains(Walk))
		{
			if (Visited.Contains(Walk))
			{
				bCycle = true;
				break;
			}
			Visited.Add(Walk);
			Walk = RedirectMap[Walk];
			Hops++;
		}

		FJsonObject ChainItem;
		ChainItem.SetStringField("oldTag", OldTag.ToString());
		ChainItem.SetStringField("immediateTarget", TargetTag.ToString());
		ChainItem.SetStringField("finalTarget", Walk.ToString());
		ChainItem.SetNumberField("hopCount", Hops);

		if (bCycle)
		{
			CircularRedirects.AddObject(ChainItem);
		}
		else
		{
			ChainedRedirects.AddObject(ChainItem);
		}
		continue;
	}

	FGameplayTag Resolved = TagsManager.RequestGameplayTag(TargetTag, false);
	if (!Resolved.IsValid())
	{
		FJsonObject Stale;
		Stale.SetStringField("oldTag", OldTag.ToString());
		Stale.SetStringField("missingTargetTag", TargetTag.ToString());
		StaleRedirects.AddObject(Stale);
	}
}

FJsonObject Report;
Report.SetNumberField("totalRedirects", RedirectMap.Num());
Report.SetNumberField("staleRedirectCount", StaleRedirects.Num());
Report.SetNumberField("chainedRedirectCount", ChainedRedirects.Num());
Report.SetNumberField("circularRedirectCount", CircularRedirects.Num());
Report.SetArrayField("staleRedirects", StaleRedirects);
Report.SetArrayField("chainedRedirects", ChainedRedirects);
Report.SetArrayField("circularRedirects", CircularRedirects);

UE_LOGFMT(LogAngelscript, Log, "GameplayTag redirect audit: {} redirects; {} stale targets, {} multi-hop chains, {} cycles.", RedirectMap.Num(), StaleRedirects.Num(), ChainedRedirects.Num(), CircularRedirects.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
