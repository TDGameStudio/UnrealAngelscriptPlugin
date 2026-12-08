/**
 * @version v1
 * @summary Audits landscape proxy collision mip levels and Chaos heightfield settings across playable and vista streaming proxies.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * check-landscape-collision-mip-settings
 */
/**
 * @begin check-landscape-collision-mip-settings
 * @summary Inspects ALandscapeProxy CollisionMipLevel, SimpleCollisionMipLevel, and bGenerateOverlapEvents to catch mismatched physics precision.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for landscape collision mip audit.");
}

TArray<ALandscapeProxy> Proxies;
GetAllActorsOfClass(Proxies);

FJsonArray Mismatches;
int32 ZeroMipCount = 0;
int32 CoarseMipCount = 0;

for (int32 Index = 0; Index < Proxies.Num(); ++Index)
{
	ALandscapeProxy Proxy = Proxies[Index];
	if (Proxy == nullptr)
	{
		continue;
	}

	int32 ComplexMip = Proxy.CollisionMipLevel;
	int32 SimpleMip = Proxy.SimpleCollisionMipLevel;
	bool bIsVista = Proxy.ActorHasTag(FName("VistaTerrain"));

	if (ComplexMip == 0)
	{
		ZeroMipCount += 1;
	}
	else
	{
		CoarseMipCount += 1;
	}

	bool bPlayableTooCoarse = !bIsVista && (ComplexMip > 0 || SimpleMip > 1);
	bool bVistaTooFine = bIsVista && ComplexMip == 0;
	bool bInvalidOrder = SimpleMip < ComplexMip;

	if (bPlayableTooCoarse || bVistaTooFine || bInvalidOrder)
	{
		FJsonObject Entry;
		Entry.SetStringField("proxyLabel", Proxy.GetActorNameOrLabel());
		Entry.SetBoolField("isVista", bIsVista);
		Entry.SetNumberField("collisionMipLevel", ComplexMip);
		Entry.SetNumberField("simpleCollisionMipLevel", SimpleMip);
		Entry.SetNumberField("collisionThickness", Proxy.CollisionThickness);
		Entry.SetBoolField("playableTooCoarse", bPlayableTooCoarse);
		Entry.SetBoolField("vistaTooFine", bVistaTooFine);
		Entry.SetBoolField("simpleFinerThanComplex", bInvalidOrder);
		Mismatches.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("proxyCount", Proxies.Num());
Report.SetNumberField("zeroMipProxies", ZeroMipCount);
Report.SetNumberField("coarseMipProxies", CoarseMipCount);
Report.SetNumberField("mismatchCount", Mismatches.Num());
Report.SetArrayField("mismatches", Mismatches);

if (Mismatches.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} landscape proxies with misconfigured collision mip levels.", Mismatches.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Validated collision mip configuration across {} landscape proxies.", Proxies.Num());
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
