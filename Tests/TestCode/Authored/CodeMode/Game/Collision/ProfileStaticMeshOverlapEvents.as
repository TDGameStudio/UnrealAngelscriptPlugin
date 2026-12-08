/**
 * @version v1
 * @summary Audits static world primitives that still enable overlap events under blocking profiles, wasting physics broadphase performance.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * profile-static-mesh-overlap-events
 */
/**
 * @begin profile-static-mesh-overlap-events
 * @summary Scans all actors for static primitive components with GenerateOverlapEvents enabled alongside BlockAll collision profiles.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for static overlap performance audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 InspectedComponents = 0;
int32 FlaggedComponents = 0;
FJsonArray Offenders;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Current = AllActors[ActorIdx];
	if (Current == nullptr)
	{
		continue;
	}

	TArray<UPrimitiveComponent> Prims;
	Current.GetComponentsByClass(Prims);
	for (int32 CompIdx = 0; CompIdx < Prims.Num(); ++CompIdx)
	{
		UPrimitiveComponent Prim = Prims[CompIdx];
		if (Prim == nullptr)
		{
			continue;
		}

		InspectedComponents += 1;
		if (!Prim.GetGenerateOverlapEvents())
		{
			continue;
		}

		FName Profile = Prim.GetCollisionProfileName();
		bool bIsBlockingStatic = (Profile == FName("BlockAll") || Profile == FName("BlockAllDynamic")) && !Prim.IsSimulatingPhysics();
		if (bIsBlockingStatic)
		{
			FlaggedComponents += 1;
			FJsonObject Item;
			Item.SetStringField("actor", Current.GetActorNameOrLabel());
			Item.SetStringField("component", Prim.GetName().ToString());
			Item.SetStringField("profile", Profile.ToString());
			Offenders.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("actorsScanned", AllActors.Num());
Report.SetNumberField("primitiveComponentsScanned", InspectedComponents);
Report.SetNumberField("unnecessaryOverlapEventCount", FlaggedComponents);
Report.SetArrayField("offenders", Offenders);

if (FlaggedComponents > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} non-simulating blocking primitives with GenerateOverlapEvents enabled.", FlaggedComponents);
}
UE_LOGFMT(LogAngelscript, Log, "Scanned {} primitive components; flagged {} overlap-event perf candidates.", InspectedComponents, FlaggedComponents);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
