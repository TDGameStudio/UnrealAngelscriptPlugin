/**
 * @version v1
 * @summary Parses collected stable PSO CSV dumps under Saved/CollectedPSOs/ to audit record volume, shader format distribution, and empty captures.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:EditorWorkflow
 *
 * audit-shader-pipeline-cache-csv-record-freshness
 */
/**
 * @begin audit-shader-pipeline-cache-csv-record-freshness
 * @summary Reads collected PSO CSV summary files in Saved/CollectedPSOs and tallies graphics versus compute PSO entries per shader format.
 * @topic CodeMode
 */
FString CollectedDir = FPaths::ProjectSavedDir() + "CollectedPSOs/";
FString ManifestPath = CollectedDir + "PsoCaptureManifest.csv";

FString ManifestText;
bool bHasManifest = FFileHelper::LoadFileToString(ManifestText, ManifestPath);

int32 GraphicsPsos = 0;
int32 ComputePsos = 0;
int32 RayTracingPsos = 0;
TMap<FString, int32> FormatCounts;

if (bHasManifest)
{
	TArray<FString> Lines;
	ManifestText.ParseIntoArrayLines(Lines, true);

	for (int32 i = 1; i < Lines.Num(); ++i)
	{
		TArray<FString> Cols;
		Lines[i].ParseIntoArray(Cols, ",", false);
		if (Cols.Num() < 2)
		{
			continue;
		}

		FString PsoType = Cols[0].TrimStartAndEnd();
		FString ShaderFmt = Cols[1].TrimStartAndEnd();

		if (PsoType == "Graphics")
		{
			GraphicsPsos += 1;
		}
		else if (PsoType == "Compute")
		{
			ComputePsos += 1;
		}
		else if (PsoType == "RayTracing")
		{
			RayTracingPsos += 1;
		}

		int32 PrevCount = 0;
		if (FormatCounts.Contains(ShaderFmt))
		{
			PrevCount = FormatCounts[ShaderFmt];
		}
		FormatCounts.Add(ShaderFmt, PrevCount + 1);
	}
}

FJsonObject FormatBreakdown;
for (auto Fmt, auto Count : FormatCounts)
{
	FormatBreakdown.SetNumberField(Fmt, Count);
}

int32 TotalRecords = GraphicsPsos + ComputePsos + RayTracingPsos;
FJsonObject Report;
Report.SetBoolField("manifestFound", bHasManifest);
Report.SetBoolField("passed", bHasManifest && TotalRecords > 0);
Report.SetNumberField("totalRecords", TotalRecords);
Report.SetNumberField("graphicsPsos", GraphicsPsos);
Report.SetNumberField("computePsos", ComputePsos);
Report.SetNumberField("rayTracingPsos", RayTracingPsos);
Report.SetObjectField("shaderFormatCounts", FormatBreakdown);

Log(f"Parsed Saved/CollectedPSOs manifest: {TotalRecords} total PSO records ({GraphicsPsos} graphics, {ComputePsos} compute).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
