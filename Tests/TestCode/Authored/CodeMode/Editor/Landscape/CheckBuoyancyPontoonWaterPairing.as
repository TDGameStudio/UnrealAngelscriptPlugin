/**
 * @version v1
 * @summary Audits BuoyancyComponent pontoon definitions, physics simulation flags, and water zone presence for floating actors.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 * @topic Cap:WaterSystem
 *
 * check-buoyancy-pontoon-water-pairing
 */
/**
 * @begin check-buoyancy-pontoon-water-pairing
 * @summary Scans level actors with UBuoyancyComponent for zero pontoons, disabled root physics simulation, or missing WaterZones in the level.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 WaterZoneCount = 0;
for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	if (AllActors[Index] != nullptr && AllActors[Index].GetClass().GetName().Contains("WaterZone"))
	{
		WaterZoneCount += 1;
	}
}

int32 BuoyantActorCount = 0;
int32 EmptyPontoonCount = 0;
int32 MissingPhysicsCount = 0;
int32 ExtremeDragCount = 0;
FJsonArray BuoyancyFindings;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UActorComponent> Comps;
	Actor.GetComponentsByClass(Comps);
	for (int32 CompIdx = 0; CompIdx < Comps.Num(); ++CompIdx)
	{
		UActorComponent Comp = Comps[CompIdx];
		if (Comp == nullptr || !Comp.GetClass().GetName().Contains("BuoyancyComponent"))
		{
			continue;
		}

		BuoyantActorCount += 1;
		int32 PontoonCount = Reflection::GetEditorArrayCount(Comp, "BuoyancyData.Pontoons");
		float DragCoeff = Reflection::GetEditorPropertyFloat(Comp, "BuoyancyData.BuoyancyDragCoefficient");
		UPrimitiveComponent RootPrim = Cast<UPrimitiveComponent>(Actor.GetRootComponent());
		bool bSimulatingPhysics = RootPrim != nullptr && RootPrim.IsSimulatingPhysics();

		FJsonArray Issues;
		if (PontoonCount == 0)
		{
			EmptyPontoonCount += 1;
			Issues.AddString("BuoyancyData.Pontoons array is empty; actor will sink immediately.");
		}
		if (!bSimulatingPhysics)
		{
			MissingPhysicsCount += 1;
			Issues.AddString("Root primitive is not simulating physics; buoyancy forces will not apply.");
		}
		if (DragCoeff < 0.0f || DragCoeff > 50.0f)
		{
			ExtremeDragCount += 1;
			Issues.AddString(FString::Format("BuoyancyDragCoefficient ({}) outside stable [0, 50] range.", DragCoeff));
		}
		if (WaterZoneCount == 0)
		{
			Issues.AddString("Level contains zero WaterZone actors for buoyancy evaluation.");
		}

		if (Issues.Num() > 0)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetNumberField("pontoonCount", PontoonCount);
			Item.SetBoolField("simulatingPhysics", bSimulatingPhysics);
			Item.SetNumberField("dragCoefficient", DragCoeff);
			Item.SetArrayField("issues", Issues);
			BuoyancyFindings.AddObject(Item);
		}
	}
}

UE_LOGFMT(LogAngelscript, Log, "Audited {} buoyant actors: {} empty pontoons, {} non-physics roots.", BuoyantActorCount, EmptyPontoonCount, MissingPhysicsCount);

FJsonObject Report;
Report.SetNumberField("waterZoneCount", WaterZoneCount);
Report.SetNumberField("buoyantActorCount", BuoyantActorCount);
Report.SetNumberField("emptyPontoonCount", EmptyPontoonCount);
Report.SetNumberField("missingPhysicsCount", MissingPhysicsCount);
Report.SetNumberField("extremeDragCount", ExtremeDragCount);
Report.SetArrayField("findings", BuoyancyFindings);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
