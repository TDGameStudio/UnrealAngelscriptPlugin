/**
 * @version v1
 * @summary Validates multi-sun DirectionalLight AtmosphereSunLightIndex assignments and simultaneous shadow-casting conflicts.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-directional-light-atmosphere-sun-indices
 */
/**
 * @begin audit-directional-light-atmosphere-sun-indices
 * @summary Scans all active DirectionalLight actors to detect colliding AtmosphereSunLightIndex slots and multiple simultaneous shadow-casting directional lights.
 * @topic CodeMode
 */
TArray<ADirectionalLight> DirLights;
GetAllActorsOfClass(DirLights);

TMap<int32, int32> SunIndexUsage;
int32 ActiveShadowCasters = 0;
int32 AtmosphereSunCount = 0;
FJsonArray LightList;

for (int32 Index = 0; Index < DirLights.Num(); ++Index)
{
	ADirectionalLight DirActor = DirLights[Index];
	if (DirActor == nullptr || DirActor.IsHidden())
	{
		continue;
	}

	UDirectionalLightComponent Comp = Cast<UDirectionalLightComponent>(DirActor.LightComponent);
	if (Comp == nullptr)
	{
		continue;
	}

	bool bIsAtmoSun = Comp.bAtmosphereSunLight;
	int32 SunIdx = Comp.AtmosphereSunLightIndex;
	bool bCastsShadows = Comp.CastShadows;
	int32 ForwardPriority = Comp.ForwardShadingPriority;

	if (bIsAtmoSun)
	{
		AtmosphereSunCount += 1;
		int32 PrevCount = 0;
		if (SunIndexUsage.Contains(SunIdx))
		{
			PrevCount = SunIndexUsage[SunIdx];
		}
		SunIndexUsage.Add(SunIdx, PrevCount + 1);
	}
	if (bCastsShadows)
	{
		ActiveShadowCasters += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("actor", DirActor.GetActorNameOrLabel());
	Entry.SetBoolField("atmosphereSunLight", bIsAtmoSun);
	Entry.SetNumberField("atmosphereSunLightIndex", SunIdx);
	Entry.SetBoolField("castsShadows", bCastsShadows);
	Entry.SetNumberField("forwardShadingPriority", ForwardPriority);
	LightList.AddObject(Entry);
}

FJsonArray Collisions;
for (auto SunSlot, auto SlotCount : SunIndexUsage)
{
	if (SlotCount > 1)
	{
		Collisions.AddString(f"AtmosphereSunLightIndex {SunSlot} is claimed by {SlotCount} DirectionalLights.");
	}
}
if (ActiveShadowCasters > 1)
{
	Collisions.AddString(f"{ActiveShadowCasters} DirectionalLights cast shadows simultaneously, doubling full-world shadow passes.");
}

if (Collisions.Num() > 0)
{
	Warning(f"DirectionalLight atmosphere audit detected {Collisions.Num()} index or shadow conflicts.");
}
else
{
	Log(f"DirectionalLight atmosphere indices clean across {DirLights.Num()} lights ({AtmosphereSunCount} atmosphere suns).");
}

FJsonObject Report;
Report.SetNumberField("directionalLightCount", DirLights.Num());
Report.SetNumberField("atmosphereSunCount", AtmosphereSunCount);
Report.SetNumberField("activeShadowCasters", ActiveShadowCasters);
Report.SetArrayField("collisions", Collisions);
Report.SetArrayField("lights", LightList);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
