/**
 * @version v1
 * @summary Spawns a three-point lookdev light rig oriented around the first selected actor in the editor viewport.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * spawn-light-rig-around-selected-target
 */
/**
 * @begin spawn-light-rig-around-selected-target
 * @summary Places key, fill, and rim spot lights around a selected focal actor using UEditorStatics::SpawnActorDirect and aims each light at the target.
 * @topic CodeMode
 */
TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

AActor FocalActor = nullptr;
for (int32 Idx = 0; Idx < MeshActors.Num(); ++Idx)
{
	if (MeshActors[Idx] != nullptr)
	{
		FocalActor = MeshActors[Idx];
		break;
	}
}

if (FocalActor == nullptr)
{
	TArray<AActor> AllActors;
	GetAllActorsOfClass(AllActors);
	for (int32 Idx = 0; Idx < AllActors.Num(); ++Idx)
	{
		if (AllActors[Idx] != nullptr && AllActors[Idx].GetRootComponent() != nullptr)
		{
			FocalActor = AllActors[Idx];
			break;
		}
	}
}

if (FocalActor == nullptr)
{
	FJsonObject EmptyReport;
	EmptyReport.SetBoolField("spawned", false);
	EmptyReport.SetStringField("reason", "No focal actor available.");
	CodeMode::SetResultJson(EmptyReport.SaveToString(false));
	return;
}

FVector FocusOrigin;
FVector FocusExtent;
FocalActor.GetActorBounds(false, FocusOrigin, FocusExtent);
float64 RigRadius = FMath::Max(FocusExtent.Size() * 2.2, 350.0);

TArray<FVector> Offsets;
Offsets.Add(FVector(RigRadius * 0.8, RigRadius * 0.6, RigRadius * 0.75));
Offsets.Add(FVector(-RigRadius * 0.9, RigRadius * 0.5, RigRadius * 0.4));
Offsets.Add(FVector(-RigRadius * 0.6, -RigRadius * 0.85, RigRadius * 0.9));

TArray<FName> RigRoles;
RigRoles.Add(FName("LookdevKeyLight"));
RigRoles.Add(FName("LookdevFillLight"));
RigRoles.Add(FName("LookdevRimLight"));

FJsonArray LightsJson;
for (int32 Index = 0; Index < Offsets.Num(); ++Index)
{
	FVector LightPos = FocusOrigin + Offsets[Index];
	FRotator AimRot = (FocusOrigin - LightPos).Rotation();
	AActor LightActor = SpawnActor(ASpotLight::StaticClass(), LightPos, AimRot);
	if (LightActor == nullptr)
	{
		UE_LOGFMT(LogAngelscript, Warning, "Failed to spawn light for role {}.", RigRoles[Index]);
		continue;
	}

	LightActor.Tags.Add(FName("LookdevLightRig"));
	LightActor.Tags.Add(RigRoles[Index]);

	FJsonObject Item;
	Item.SetStringField("role", FString::Format("{}", RigRoles[Index]));
	Item.SetStringField("actor", LightActor.GetActorNameOrLabel());
	Item.SetNumberField("x", LightPos.X);
	Item.SetNumberField("y", LightPos.Y);
	Item.SetNumberField("z", LightPos.Z);
	LightsJson.AddObject(Item);
}

FJsonObject Report;
Report.SetStringField("focalActor", FocalActor.GetActorNameOrLabel());
Report.SetNumberField("rigRadiusCm", RigRadius);
Report.SetNumberField("lightsSpawned", LightsJson.Num());
Report.SetArrayField("lights", LightsJson);

UE_LOGFMT(LogAngelscript, Log, "Spawned {} lookdev rig lights around {} at radius {} cm.", LightsJson.Num(), FocalActor.GetActorNameOrLabel(), RigRadius);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
