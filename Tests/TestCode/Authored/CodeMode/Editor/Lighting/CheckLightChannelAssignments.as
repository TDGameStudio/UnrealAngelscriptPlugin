/**
 * @version v1
 * @summary Audits light components for non-default lighting channel assignments used by character or cinematic light rigs.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 *
 * check-light-channel-assignments
 */
/**
 * @begin check-light-channel-assignments
 * @summary Reads LightingChannels on every light component via FPropertyBridge and lists lights assigned to non-default channels.
 * @topic CodeMode
 */
TArray<ALight> Lights;
GetAllActorsOfClass(Lights);

int32 TotalInspected = 0;
int32 CustomChannelCount = 0;
FJsonArray CustomLights;

for (int32 Index = 0; Index < Lights.Num(); ++Index)
{
	ALight LightActor = Lights[Index];
	if (LightActor == nullptr)
	{
		continue;
	}

	TArray<ULightComponent> Comps;
	LightActor.GetComponentsByClass(Comps);
	for (int32 CompIdx = 0; CompIdx < Comps.Num(); ++CompIdx)
	{
		ULightComponent LightComp = Comps[CompIdx];
		if (LightComp == nullptr)
		{
			continue;
		}

		TotalInspected += 1;
		FString ChannelsText = CodeMode::Reflection::GetPropertyText(LightComp, "LightingChannels");
		bool bUsesChannel1 = ChannelsText.Contains("bChannel1=True");
		bool bUsesChannel2 = ChannelsText.Contains("bChannel2=True");
		bool bMissingChannel0 = ChannelsText.Contains("bChannel0=False");

		if (bUsesChannel1 || bUsesChannel2 || bMissingChannel0)
		{
			CustomChannelCount += 1;
			FJsonObject Item;
			Item.SetStringField("actor", LightActor.GetActorNameOrLabel());
			Item.SetStringField("lightingChannels", ChannelsText);
			Item.SetBoolField("usesChannel1", bUsesChannel1);
			Item.SetBoolField("usesChannel2", bUsesChannel2);
			Item.SetBoolField("excludesDefaultChannel0", bMissingChannel0);
			CustomLights.AddObject(Item);
		}
	}
}

UE_LOGFMT(LogAngelscript, Log, "Inspected {} lights; found {} lights with non-default lighting channels.", TotalInspected, CustomChannelCount);

FJsonObject Report;
Report.SetNumberField("inspectedLights", TotalInspected);
Report.SetNumberField("customChannelCount", CustomChannelCount);
Report.SetArrayField("customChannelLights", CustomLights);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
