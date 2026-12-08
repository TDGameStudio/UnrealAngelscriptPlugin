/**
 * @version v1
 * @summary Detects orphaned MassEntity fragments and conflicting tag combinations in active archetypes.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MassEntity
 *
 * detect-orphaned-mass-fragments-and-tags
 */
/**
 * @begin detect-orphaned-mass-fragments-and-tags
 * @summary Scans FMassEntityManager archetype compositions for missing prerequisite fragments or stale lifecycle tags.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for orphaned Mass fragment audit.");
}

UMassEntitySubsystem MassSubsystem = MassDebug::GetEntitySubsystem(World);
if (MassSubsystem == nullptr)
{
	Throw("UMassEntitySubsystem is not initialized in this world.");
}

TArray<FMassCompositionCheckInfo> Compositions;
MassDebug::InspectArchetypeCompositions(MassSubsystem, Compositions);

int32 OrphanedEntityTotal = 0;
FJsonArray AnomalousCompositions;

for (int32 Index = 0; Index < Compositions.Num(); ++Index)
{
	FMassCompositionCheckInfo Comp = Compositions[Index];
	if (Comp.EntityCount <= 0)
	{
		continue;
	}

	bool bMoveWithoutTransform = Comp.bHasVelocityFragment && !Comp.bHasTransformFragment;
	bool bRepresentationWithoutLOD = Comp.bHasRepresentationFragment && !Comp.bHasLODFragment;
	bool bDeadWithActiveMoveTag = Comp.bHasDeadTag && Comp.bHasMoveTargetFragment;

	if (bMoveWithoutTransform || bRepresentationWithoutLOD || bDeadWithActiveMoveTag)
	{
		OrphanedEntityTotal += Comp.EntityCount;
		FJsonObject Item;
		Item.SetStringField("archetypeHash", Comp.ArchetypeHashHex);
		Item.SetNumberField("entityCount", Comp.EntityCount);
		Item.SetBoolField("moveWithoutTransform", bMoveWithoutTransform);
		Item.SetBoolField("representationWithoutLOD", bRepresentationWithoutLOD);
		Item.SetBoolField("deadWithActiveMoveTarget", bDeadWithActiveMoveTag);
		AnomalousCompositions.AddObject(Item);
		UE_LOGFMT(LogAngelscript, Warning, "Orphaned Mass composition {} affects {} entities.", Comp.ArchetypeHashHex, Comp.EntityCount);
	}
}

FJsonObject Report;
Report.SetNumberField("checkedCompositions", Compositions.Num());
Report.SetNumberField("anomalousArchetypeCount", AnomalousCompositions.Num());
Report.SetNumberField("affectedEntityTotal", OrphanedEntityTotal);
Report.SetArrayField("anomalousCompositions", AnomalousCompositions);

UE_LOGFMT(LogAngelscript, Log, "Mass orphaned fragment audit: {} anomalous archetypes affecting {} entities.", AnomalousCompositions.Num(), OrphanedEntityTotal);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
