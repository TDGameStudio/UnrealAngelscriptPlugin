/**
 * @summary Verifies the level atmosphere stack for missing prerequisites or duplicate singleton sky actors.
 * @topic CodeMode, EditorTest, Editor, Rendering, CodeModeEditor, Status:SupportedNow, Fixture:EditorSceneLevel, Access:ReadOnly, ExpectedOutcome:ExecPassed, Cap:ActorScene
 */

/**
 * @begin validate-sky-atmo-and-volumetric-cloud-pairing
 * @summary Counts directional lights, sky lights, sky atmospheres, volumetric clouds, and height fog to detect incomplete or duplicated sky rigs.
 * @topic CodeMode
 */
TArray<ADirectionalLight> DirLights;
TArray<ASkyLight> SkyLights;
TArray<ASkyAtmosphere> SkyAtmospheres;
TArray<AVolumetricCloud> VolumetricClouds;
TArray<AExponentialHeightFog> HeightFogs;

GetAllActorsOfClass(DirLights);
GetAllActorsOfClass(SkyLights);
GetAllActorsOfClass(SkyAtmospheres);
GetAllActorsOfClass(VolumetricClouds);
GetAllActorsOfClass(HeightFogs);

FJsonArray WarningsList;
if (SkyAtmospheres.Num() > 1)
{
	WarningsList.AddString("DuplicateSkyAtmosphere");
}
if (VolumetricClouds.Num() > 1)
{
	WarningsList.AddString("DuplicateVolumetricCloud");
}
if (VolumetricClouds.Num() > 0 && SkyAtmospheres.Num() == 0)
{
	WarningsList.AddString("VolumetricCloudWithoutSkyAtmosphere");
}
if (SkyAtmospheres.Num() > 0 && DirLights.Num() == 0)
{
	WarningsList.AddString("SkyAtmosphereWithoutDirectionalLight");
}
if (SkyAtmospheres.Num() > 0 && SkyLights.Num() == 0)
{
	WarningsList.AddString("SkyAtmosphereWithoutSkyLight");
}

if (WarningsList.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Sky stack audit found {} configuration issues.", WarningsList.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Sky stack is balanced: Dir={}, SkyLight={}, SkyAtmo={}, Clouds={}, Fog={}.", DirLights.Num(), SkyLights.Num(), SkyAtmospheres.Num(), VolumetricClouds.Num(), HeightFogs.Num());
}

FJsonObject Report;
Report.SetNumberField("directionalLightCount", DirLights.Num());
Report.SetNumberField("skyLightCount", SkyLights.Num());
Report.SetNumberField("skyAtmosphereCount", SkyAtmospheres.Num());
Report.SetNumberField("volumetricCloudCount", VolumetricClouds.Num());
Report.SetNumberField("heightFogCount", HeightFogs.Num());
Report.SetArrayField("warnings", WarningsList);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
