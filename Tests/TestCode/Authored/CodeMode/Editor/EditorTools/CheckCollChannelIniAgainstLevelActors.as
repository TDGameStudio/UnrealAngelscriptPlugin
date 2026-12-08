/**
 * @version v1
 * @summary Cross-checks custom collision profiles defined in DefaultEngine.ini via GConfig against all UPrimitiveComponent profiles in the active world.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * check-coll-channel-ini-against-level-actors
 */
/**
 * @begin check-coll-channel-ini-against-level-actors
 * @summary Reads [/Script/Engine.CollisionProfile] from DefaultEngine.ini via GConfig and flags level primitive components referencing undefined or Custom profiles.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for collision profile audit.");
}

TArray<FString> ProfileLines;
Config::GetSection("/Script/Engine.CollisionProfile", ProfileLines, "DefaultEngine.ini");

TSet<FString> ConfiguredProfiles;
ConfiguredProfiles.Add("NoCollision");
ConfiguredProfiles.Add("BlockAll");
ConfiguredProfiles.Add("BlockAllDynamic");
ConfiguredProfiles.Add("OverlapAll");
ConfiguredProfiles.Add("OverlapAllDynamic");
ConfiguredProfiles.Add("Pawn");
ConfiguredProfiles.Add("Trigger");
ConfiguredProfiles.Add("WorldStatic");
ConfiguredProfiles.Add("WorldDynamic");
ConfiguredProfiles.Add("PhysicsActor");

for (int32 Index = 0; Index < ProfileLines.Num(); ++Index)
{
	FString Line = ProfileLines[Index];
	int32 NamePos = Line.Find("Name=\"");
	if (NamePos >= 0)
	{
		FString Tail = Line.Mid(NamePos + 6);
		int32 EndQuote = Tail.Find("\"");
		if (EndQuote > 0)
		{
			ConfiguredProfiles.Add(Tail.Left(EndQuote));
		}
	}
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray UnmatchedComponents;
int32 TotalPrimitives = 0;
int32 CustomProfileCount = 0;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UPrimitiveComponent> Primitives;
	Actor.GetComponentsByClass(Primitives);
	for (int32 CompIdx = 0; CompIdx < Primitives.Num(); ++CompIdx)
	{
		UPrimitiveComponent Prim = Primitives[CompIdx];
		if (Prim == nullptr)
		{
			continue;
		}

		TotalPrimitives += 1;
		FString ProfileName = Prim.GetCollisionProfileName().ToString();
		if (ProfileName == "Custom")
		{
			CustomProfileCount += 1;
		}
		else if (!ConfiguredProfiles.Contains(ProfileName))
		{
			FJsonObject Issue;
			Issue.SetStringField("actor", Actor.GetActorNameOrLabel());
			Issue.SetStringField("component", Prim.GetName());
			Issue.SetStringField("profile", ProfileName);
			UnmatchedComponents.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("configuredProfileCount", ConfiguredProfiles.Num());
Report.SetNumberField("totalPrimitives", TotalPrimitives);
Report.SetNumberField("customProfileCount", CustomProfileCount);
Report.SetNumberField("unmatchedProfileCount", UnmatchedComponents.Num());
Report.SetArrayField("unmatchedComponents", UnmatchedComponents);

UE_LOGFMT(LogAngelscript, Log, "Collision profile INI audit: {} primitives checked, {} Custom, {} unmatched.", TotalPrimitives, CustomProfileCount, UnmatchedComponents.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
