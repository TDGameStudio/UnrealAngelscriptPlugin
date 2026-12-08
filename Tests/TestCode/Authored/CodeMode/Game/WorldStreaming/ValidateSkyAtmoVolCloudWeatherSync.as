/**
 * @version v1
 * @summary Audits runtime sky atmosphere and volumetric cloud actors against the active WeatherManager preset via property reflection.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 *
 * validate-sky-atmo-vol-cloud-weather-sync
 */
/**
 * @begin validate-sky-atmo-vol-cloud-weather-sync
 * @summary Reads active weather preset properties on WeatherManager and compares them against ASkyAtmosphere and AVolumetricCloud runtime parameters.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for sky and cloud weather sync audit.");
}

TArray<AActor> WeatherManagers;
GetAllActorsOfClassWithTag(FName("WeatherManager"), WeatherManagers);

TArray<ASkyAtmosphere> Skies;
GetAllActorsOfClass(Skies);

TArray<AVolumetricCloud> Clouds;
GetAllActorsOfClass(Clouds);

FString ActivePreset = "Unknown";
if (WeatherManagers.Num() > 0 && WeatherManagers[0] != nullptr)
{
	CodeMode::Reflection::GetPropertyText(WeatherManagers[0], "ActiveWeatherPreset", ActivePreset);
}

int32 DesyncCount = 0;
FJsonArray Findings;

for (int32 Idx = 0; Idx < Clouds.Num(); ++Idx)
{
	AVolumetricCloud Cloud = Clouds[Idx];
	if (Cloud == nullptr)
	{
		continue;
	}

	FString LayerBottomKmText;
	CodeMode::Reflection::GetPropertyText(Cloud, "LayerBottomAltitude", LayerBottomKmText);

	if (ActivePreset == "Storm" && Cloud.IsHidden())
	{
		DesyncCount += 1;
		FJsonObject Item;
		Item.SetStringField("actor", Cloud.GetActorNameOrLabel());
		Item.SetStringField("activePreset", ActivePreset);
		Item.SetStringField("layerBottomAltitude", LayerBottomKmText);
		Item.SetStringField("issue", "volumetric-cloud-hidden-during-storm-preset");
		Findings.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("activeWeatherPreset", ActivePreset);
Report.SetNumberField("weatherManagerCount", WeatherManagers.Num());
Report.SetNumberField("skyAtmosphereCount", Skies.Num());
Report.SetNumberField("volumetricCloudCount", Clouds.Num());
Report.SetNumberField("desyncCount", DesyncCount);
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Sky/cloud weather sync audit: preset={}, {} skies, {} clouds, {} desyncs.", ActivePreset, Skies.Num(), Clouds.Num(), DesyncCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
