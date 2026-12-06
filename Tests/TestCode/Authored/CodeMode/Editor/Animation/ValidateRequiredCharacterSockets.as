/**
 * @version v1
 * @summary Validates that humanoid character skeletons define all required gameplay attachment sockets with valid scale transforms.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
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
RequiredSockets.Add(n"hand_r_weapon");
RequiredSockets.Add(n"hand_l_shield");
RequiredSockets.Add(n"head_attach");
RequiredSockets.Add(n"pelvis_root");

TArray<FAssetData> Assets;
AssetRegistry::GetAssetsByPath(n"/Game/Characters/Humanoid", Assets, true);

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
			MissingSockets.AddString(f"{SocketName}");
			continue;
		}

		FVector RelScale = Socket.RelativeScale;
		if (Math::IsNearlyZero(RelScale.X) || Math::IsNearlyZero(RelScale.Y) || Math::IsNearlyZero(RelScale.Z))
		{
			DegenerateScaleSockets.AddString(f"{SocketName}");
		}
	}

	if (MissingSockets.Num() > 0 || DegenerateScaleSockets.Num() > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("skeleton", Skeleton.GetPathName());
		Entry.SetArrayField("missingSockets", MissingSockets);
		Entry.SetArrayField("degenerateScaleSockets", DegenerateScaleSockets);
		Findings.AddObject(Entry);
		Warning(f"Skeleton {Skeleton.GetName()} missing {MissingSockets.Num()} required sockets and has {DegenerateScaleSockets.Num()} zero-scale sockets.");
	}
}

FJsonObject Report;
Report.SetNumberField("scannedSkeletons", ScannedCount);
Report.SetNumberField("requiredSocketCount", RequiredSockets.Num());
Report.SetNumberField("nonCompliantSkeletons", Findings.Num());
Report.SetArrayField("findings", Findings);

Log(f"Validated required sockets across {ScannedCount} humanoid skeletons; {Findings.Num()} require fixes.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
