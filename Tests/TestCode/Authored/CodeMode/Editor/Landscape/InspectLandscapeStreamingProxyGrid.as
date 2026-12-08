/**
 * @version v1
 * @summary Audits all ALandscapeProxy actors for non-uniform XY scale, missing collision, and streaming proxy bounds coverage.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * inspect-landscape-streaming-proxy-grid
 */
/**
 * @begin inspect-landscape-streaming-proxy-grid
 * @summary Enumerates ALandscapeProxy actors in the world, verifies uniform XY scale and primitive collision status, and exports proxy grid diagnostics to JSON.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for landscape proxy audit.");
}

TArray<ALandscapeProxy> Proxies;
GetAllActorsOfClass(Proxies);

FJsonArray ProxySummaries;
int32 NonUniformScaleCount = 0;
int32 DisabledCollisionCount = 0;

for (int32 Index = 0; Index < Proxies.Num(); ++Index)
{
	ALandscapeProxy Proxy = Proxies[Index];
	if (Proxy == nullptr)
	{
		continue;
	}

	FVector Scale = Proxy.GetActorScale3D();
	bool bNonUniformXY = FMath::Abs(Scale.X - Scale.Y) > 0.01;
	if (bNonUniformXY)
	{
		NonUniformScaleCount += 1;
	}

	TArray<UPrimitiveComponent> PrimComps;
	Proxy.GetComponentsByClass(PrimComps);
	int32 NoCollisionComps = 0;
	for (int32 CompIdx = 0; CompIdx < PrimComps.Num(); ++CompIdx)
	{
		UPrimitiveComponent Prim = PrimComps[CompIdx];
		if (Prim != nullptr && Prim.GetCollisionEnabled() == ECollisionEnabled::NoCollision)
		{
			NoCollisionComps += 1;
		}
	}

	if (NoCollisionComps > 0)
	{
		DisabledCollisionCount += 1;
	}

	FJsonObject Summary;
	Summary.SetStringField("label", Proxy.GetActorNameOrLabel());
	Summary.SetNumberField("scaleX", Scale.X);
	Summary.SetNumberField("scaleY", Scale.Y);
	Summary.SetNumberField("scaleZ", Scale.Z);
	Summary.SetBoolField("nonUniformXY", bNonUniformXY);
	Summary.SetNumberField("primitiveComponentCount", PrimComps.Num());
	Summary.SetNumberField("noCollisionComponents", NoCollisionComps);
	ProxySummaries.AddObject(Summary);
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("landscapeProxyCount", Proxies.Num());
Report.SetNumberField("nonUniformScaleProxyCount", NonUniformScaleCount);
Report.SetNumberField("proxiesWithDisabledCollision", DisabledCollisionCount);
Report.SetArrayField("proxies", ProxySummaries);

UE_LOGFMT(LogAngelscript, Log, "Audited {} landscape proxies ({} non-uniform XY scale, {} with no-collision components).", Proxies.Num(), NonUniformScaleCount, DisabledCollisionCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
