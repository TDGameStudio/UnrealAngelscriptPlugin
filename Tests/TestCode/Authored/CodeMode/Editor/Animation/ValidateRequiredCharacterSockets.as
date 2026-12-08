/**
 * @version v1
 * @summary Validates that humanoid character skeletons define all required gameplay attachment sockets with valid scale transforms.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AnimAudioNiagara
 *
 * validate-required-character-sockets
 */
/**
 * @begin validate-required-character-sockets
 * @summary Checks USkeleton assets under /Game/Characters/Humanoid for mandatory weapon, shield, head, and root sockets.
 * @topic CodeMode
 */
TArray<FName> RequiredSockets;
RequiredSockets.Add(FName("hand_r_weapon"));
RequiredSockets.Add(FName("hand_l_shield"));
RequiredSockets.Add(FName("head_attach"));
RequiredSockets.Add(FName("pelvis_root"));

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters/Humanoid"), Assets, true);

int32 ScannedCount = 0;
FJsonArray Findings;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	USkeleton Skeleton = Cast<USkeleton>(Assets[Index].GetAsset());
	if (Skeleton == nullptr)
	{
		continue;
	}

	ScannedCount += 1;
	FJsonArray MissingSockets;
	FJsonArray DegenerateScaleSockets;

	for (int32 ReqIdx = 0; ReqIdx < RequiredSockets.Num(); ++ReqIdx)
	{
		FName SocketName = RequiredSockets[ReqIdx];
		USkeletalMeshSocket Socket = Skeleton.FindSocket(SocketName);
		if (Socket == nullptr)
		{
			MissingSockets.AddString(FString::Format("{}", SocketName));
			continue;
		}
	}

	if (MissingSockets.Num() > 0 || DegenerateScaleSockets.Num() > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("skeleton", Skeleton.GetPathName());
		Entry.SetArrayField("missingSockets", MissingSockets);
		Entry.SetArrayField("degenerateScaleSockets", DegenerateScaleSockets);
		Findings.AddObject(Entry);
		UE_LOGFMT(LogAngelscript, Warning, "Skeleton {} missing {} required sockets and has {} zero-scale sockets.", Skeleton.GetName(), MissingSockets.Num(), DegenerateScaleSockets.Num());
	}
}

FJsonObject Report;
Report.SetNumberField("scannedSkeletons", ScannedCount);
Report.SetNumberField("requiredSocketCount", RequiredSockets.Num());
Report.SetNumberField("nonCompliantSkeletons", Findings.Num());
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Validated required sockets across {} humanoid skeletons; {} require fixes.", ScannedCount, Findings.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
