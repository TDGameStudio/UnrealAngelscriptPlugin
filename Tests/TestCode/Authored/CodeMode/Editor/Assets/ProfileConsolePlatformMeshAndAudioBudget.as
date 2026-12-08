/**
 * @version v1
 * @summary Evaluates StaticMesh triangle counts and SoundWave durations under /Game/Levels/ConsoleShipping/ against console platform shipping budgets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistryTags
 *
 * profile-console-platform-mesh-and-audio-budget
 */
/**
 * @begin profile-console-platform-mesh-and-audio-budget
 * @summary Reads Triangles tags on StaticMeshes and Duration tags on SoundWaves under /Game/Levels/ConsoleShipping/ to flag console budget overruns.
 * @topic CodeMode
 */
TArray<FAssetData> ConsoleAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Levels/ConsoleShipping"), ConsoleAssets, true);

const int32 MaxStaticMeshTris = 150000;
const float32 MaxNonStreamedAudioSec = 15.0f;
int32 MeshesChecked = 0;
int32 SoundsChecked = 0;
FJsonArray MeshOverruns;
FJsonArray AudioOverruns;

for (int32 Index = 0; Index < ConsoleAssets.Num(); ++Index)
{
	FAssetData Asset = ConsoleAssets[Index];
	FName ClassName = Asset.AssetClassPath.AssetName;

	if (ClassName == FName("StaticMesh"))
	{
		MeshesChecked += 1;
		FString TriTag;
		if (IAssetRegistry::GetAssetTagValue(Asset, FName("Triangles"), TriTag) && !TriTag.IsEmpty())
		{
			int32 Tris = String::Conv_StringToInt(TriTag);
			if (Tris > MaxStaticMeshTris)
			{
				FJsonObject MeshHit;
				MeshHit.SetStringField("packageName", FString::Format("{}", Asset.PackageName));
				MeshHit.SetNumberField("triangles", Tris);
				MeshHit.SetNumberField("budgetLimit", MaxStaticMeshTris);
				MeshOverruns.AddObject(MeshHit);
			}
		}
	}
	else if (ClassName == FName("SoundWave"))
	{
		SoundsChecked += 1;
		FString DurTag;
		FString StreamTag;
		IAssetRegistry::GetAssetTagValue(Asset, FName("Duration"), DurTag);
		IAssetRegistry::GetAssetTagValue(Asset, FName("bStreaming"), StreamTag);
		float32 DurationSec = String::Conv_StringToFloat(DurTag);
		bool bIsStreaming = StreamTag == "True" || StreamTag == "1";

		if (DurationSec > MaxNonStreamedAudioSec && !bIsStreaming)
		{
			FJsonObject AudioHit;
			AudioHit.SetStringField("packageName", FString::Format("{}", Asset.PackageName));
			AudioHit.SetNumberField("durationSeconds", DurationSec);
			AudioHit.SetBoolField("isStreaming", bIsStreaming);
			AudioOverruns.AddObject(AudioHit);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("staticMeshesChecked", MeshesChecked);
Report.SetNumberField("soundWavesChecked", SoundsChecked);
Report.SetNumberField("meshOverrunCount", MeshOverruns.Num());
Report.SetNumberField("audioOverrunCount", AudioOverruns.Num());
Report.SetArrayField("meshOverruns", MeshOverruns);
Report.SetArrayField("audioOverruns", AudioOverruns);

if (MeshOverruns.Num() > 0 || AudioOverruns.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Console budget audit flagged {} heavy StaticMeshes and {} long non-streamed SoundWaves.", MeshOverruns.Num(), AudioOverruns.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Console shipping content passed: {} StaticMeshes and {} SoundWaves within budget.", MeshesChecked, SoundsChecked);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
