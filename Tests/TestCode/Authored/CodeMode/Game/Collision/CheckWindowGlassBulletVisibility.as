/**
 * @version v1
 * @summary Audits window pane actors by comparing visibility and dynamic projectile channel trace responses across each pane.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-window-glass-bullet-visibility
 */
/**
 * @begin check-window-glass-bullet-visibility
 * @summary Fires both ECC_Visibility and ECC_WorldDynamic traces through WindowPane actors to verify glazing collision rules.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for window glass trace audit.");
}

TArray<AActor> Windows;
GetAllActorsOfClassWithTag(FName("WindowPane"), Windows);

int32 CompliantPanes = 0;
int32 OpaqueToVisibilityCount = 0;
int32 NonBlockingDynamicCount = 0;
FJsonArray Anomalies;

for (int32 Index = 0; Index < Windows.Num(); ++Index)
{
	AActor Pane = Windows[Index];
	if (Pane == nullptr)
	{
		continue;
	}

	FVector Center = Pane.GetActorLocation();
	FVector Normal = Pane.GetActorRotation().Vector().GetSafeNormal();
	FVector Start = Center - Normal * 120.0;
	FVector End = Center + Normal * 120.0;
	FCollisionQueryParams Params;

	FHitResult VisHit;
	bool bVisHit = World.LineTraceSingleByChannel(VisHit, Start, End, ECollisionChannel::ECC_Visibility, Params);
	bool bPaneBlocksVis = bVisHit && VisHit.GetActor() == Pane;

	FHitResult DynHit;
	bool bDynHit = World.LineTraceSingleByChannel(DynHit, Start, End, ECollisionChannel::ECC_WorldDynamic, Params);
	bool bPaneBlocksDyn = bDynHit && DynHit.GetActor() == Pane;

	if (bPaneBlocksVis)
	{
		OpaqueToVisibilityCount += 1;
	}
	if (!bPaneBlocksDyn)
	{
		NonBlockingDynamicCount += 1;
	}

	if (!bPaneBlocksVis && bPaneBlocksDyn)
	{
		CompliantPanes += 1;
	}
	else
	{
		FJsonObject Item;
		Item.SetStringField("window", Pane.GetActorNameOrLabel());
		Item.SetBoolField("blocksVisibility", bPaneBlocksVis);
		Item.SetBoolField("blocksWorldDynamic", bPaneBlocksDyn);
		Anomalies.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("windowsAudited", Windows.Num());
Report.SetNumberField("compliantPanes", CompliantPanes);
Report.SetNumberField("opaqueToVisibility", OpaqueToVisibilityCount);
Report.SetNumberField("missingDynamicBlock", NonBlockingDynamicCount);
Report.SetArrayField("anomalies", Anomalies);

UE_LOGFMT(LogAngelscript, Log, "Window glazing trace audit: {} compliant, {} anomalies across {} panes.", CompliantPanes, Anomalies.Num(), Windows.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
