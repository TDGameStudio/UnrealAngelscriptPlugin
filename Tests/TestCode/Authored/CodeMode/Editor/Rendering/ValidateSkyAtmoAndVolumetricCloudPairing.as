/**
 * @version v1
 * @summary Verifies the level atmosphere stack for missing prerequisites or duplicate singleton sky actors.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * validate-sky-atmo-and-volumetric-cloud-pairing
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
	Warning(f"Sky stack audit found {WarningsList.Num()} configuration issues.");
}
else
{
	Log(f"Sky stack is balanced: Dir={DirLights.Num()}, SkyLight={SkyLights.Num()}, SkyAtmo={SkyAtmospheres.Num()}, Clouds={VolumetricClouds.Num()}, Fog={HeightFogs.Num()}.");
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
