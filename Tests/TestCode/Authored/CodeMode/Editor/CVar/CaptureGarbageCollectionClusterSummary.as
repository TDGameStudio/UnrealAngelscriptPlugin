/**
 * @version v1
 * @summary Captures garbage collection cluster statistics via ExecAndCapture to detect fragmented GC clusters and elevated root-set pressure.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * capture-garbage-collection-cluster-summary
 */
/**
 * @begin capture-garbage-collection-cluster-summary
 * @summary Executes gc.ListClusters via Console::ExecAndCapture and extracts cluster totals, average cluster size, and oversized cluster warnings.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for GC cluster diagnostics.");
}

FString ClusterRaw = Console::ExecAndCapture(World, "gc.ListClusters");
TArray<FString> Lines;
ClusterRaw.ParseIntoArrayLines(Lines, true);

int32 ClusterCount = 0;
int32 TotalClusteredObjects = 0;
int32 LargestClusterSize = 0;
FString LargestClusterRoot = "";

for (int32 Index = 0; Index < Lines.Num(); ++Index)
{
	FString Line = Lines[Index].TrimStartAndEnd();
	if (!Line.Contains("objects"))
	{
		continue;
	}

	ClusterCount += 1;
	int32 OpenParen = Line.Find("(");
	int32 ObjectsPos = Line.Find("objects");
	if (OpenParen >= 0 && ObjectsPos > OpenParen)
	{
		FString CountStr = Line.Mid(OpenParen + 1, ObjectsPos - OpenParen - 1).TrimStartAndEnd();
		int32 Size = String::Conv_StringToInt(CountStr);
		TotalClusteredObjects += Size;
		if (Size > LargestClusterSize)
		{
			LargestClusterSize = Size;
			LargestClusterRoot = Line.Left(OpenParen).TrimStartAndEnd();
		}
	}
}

float32 AvgObjectsPerCluster = ClusterCount > 0 ? float32(TotalClusteredObjects) / float32(ClusterCount) : 0.0f;

FJsonObject Report;
Report.SetNumberField("clusterCount", ClusterCount);
Report.SetNumberField("totalClusteredObjects", TotalClusteredObjects);
Report.SetNumberField("avgObjectsPerCluster", AvgObjectsPerCluster);
Report.SetNumberField("largestClusterSize", LargestClusterSize);
Report.SetStringField("largestClusterRoot", LargestClusterRoot);

UE_LOGFMT(LogAngelscript, Log, "Captured GC clusters: {} clusters covering {} objects (largest={}).", ClusterCount, TotalClusteredObjects, LargestClusterSize);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
