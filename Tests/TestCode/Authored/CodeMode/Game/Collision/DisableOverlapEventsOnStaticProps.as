/**
 * @version v1
 * @summary Disables unnecessary physics overlap event generation on tagged static decorative props inside an editor transaction.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * disable-overlap-events-on-static-decorative-props
 */
/**
 * @begin disable-overlap-events-on-static-decorative-props
 * @summary Finds DecorativeProp actors with non-trigger primitive components generating overlap events, marks them modified, and disables overlap events.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for decorative prop overlap cleanup.");
}

TArray<AActor> Props;
GetAllActorsOfClassWithTag(FName("DecorativeProp"), Props);

int32 ComponentsUpdated = 0;
int32 SkippedTriggers = 0;
FJsonArray UpdatedList;

for (int32 Index = 0; Index < Props.Num(); ++Index)
{
	AActor Prop = Props[Index];
	if (Prop == nullptr)
	{
		continue;
	}

	TArray<UPrimitiveComponent> Prims;
	Prop.GetComponentsByClass(Prims);
	for (int32 C = 0; C < Prims.Num(); ++C)
	{
		UPrimitiveComponent Prim = Prims[C];
		if (Prim == nullptr || !Prim.GetGenerateOverlapEvents())
		{
			continue;
		}

		FName Profile = Prim.GetCollisionProfileName();
		if (Profile == FName("Trigger") || Profile == FName("OverlapAll") || Profile == FName("OverlapAllDynamic"))
		{
			SkippedTriggers += 1;
			continue;
		}

		Prim.Modify();
		Prim.SetGenerateOverlapEvents(false);
		ComponentsUpdated += 1;

		FJsonObject Entry;
		Entry.SetStringField("actor", Prop.GetActorNameOrLabel());
		Entry.SetStringField("component", Prim.GetName().ToString());
		Entry.SetStringField("profile", Profile.ToString());
		UpdatedList.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("decorativePropsScanned", Props.Num());
Report.SetNumberField("componentsUpdated", ComponentsUpdated);
Report.SetNumberField("skippedTriggerComponents", SkippedTriggers);
Report.SetArrayField("updatedComponents", UpdatedList);

UE_LOGFMT(LogAngelscript, Log, "Disabled overlap events on {} decorative prop components ({} trigger profiles preserved).", ComponentsUpdated, SkippedTriggers);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
