/**
 * @version v1
 * @summary Spawns a three-point lookdev light rig oriented around the first selected actor in the editor viewport.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * spawn-light-rig-around-selected-target
 */
/**
 * @begin spawn-light-rig-around-selected-target
 * @summary Places key, fill, and rim spot lights around a selected focal actor using UEditorStatics::SpawnActorDirect and aims each light at the target.
 * @topic CodeMode
 */
UEditorActorSubsystem ActorSub = UEditorActorSubsystem::Get();
if (ActorSub == nullptr)
{
	Throw("UEditorActorSubsystem is unavailable.");
}

TArray<AActor> Selected = ActorSub.GetSelectedLevelActors();
if (Selected.Num() == 0 || Selected[0] == nullptr)
{
	Warning("Select at least one focal actor before spawning a three-point light rig.");
	FJsonObject EmptyReport;
	EmptyReport.SetBoolField("spawned", false);
	EmptyReport.SetStringField("reason", "No selected focal actor.");
	CodeMode::SetResultJson(EmptyReport.SaveToString(false));
	return;
}

AActor FocalActor = Selected[0];
FVector FocusOrigin;
FVector FocusExtent;
FocalActor.GetActorBounds(false, FocusOrigin, FocusExtent);
float64 RigRadius = Math::Max(FocusExtent.Size() * 2.2, 350.0);

TArray<FVector> Offsets;
Offsets.Add(FVector(RigRadius * 0.8, RigRadius * 0.6, RigRadius * 0.75));
Offsets.Add(FVector(-RigRadius * 0.9, RigRadius * 0.5, RigRadius * 0.4));
Offsets.Add(FVector(-RigRadius * 0.6, -RigRadius * 0.85, RigRadius * 0.9));

TArray<FName> RigRoles;
RigRoles.Add(n"LookdevKeyLight");
RigRoles.Add(n"LookdevFillLight");
RigRoles.Add(n"LookdevRimLight");

FJsonArray LightsJson;
for (int32 Index = 0; Index < Offsets.Num(); ++Index)
{
	FVector LightPos = FocusOrigin + Offsets[Index];
	FRotator AimRot = (FocusOrigin - LightPos).Rotation();
	AActor LightActor = UEditorStatics::SpawnActorDirect(ASpotLight::StaticClass(), LightPos, AimRot);
	if (LightActor == nullptr)
	{
		Warning(f"Failed to spawn light for role {RigRoles[Index]}.");
		continue;
	}

	LightActor.Tags.Add(n"LookdevLightRig");
	LightActor.Tags.Add(RigRoles[Index]);

	FJsonObject Item;
	Item.SetStringField("role", f"{RigRoles[Index]}");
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

Log(f"Spawned {LightsJson.Num()} lookdev rig lights around {FocalActor.GetActorNameOrLabel()} at radius {RigRadius} cm.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
