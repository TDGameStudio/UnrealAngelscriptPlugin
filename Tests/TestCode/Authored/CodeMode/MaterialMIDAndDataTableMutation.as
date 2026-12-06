/**
 * @version v1
 * @summary UMaterialInstanceDynamic parameter round-trip on primitive components plus transient UDataTable and UObject metadata inspection.
 * @topic CodeMode
 * @topic CodeModeGame
 *
 * dynamic-material-parameter-roundtrip
 * transient-datatable-and-object-metadata
 */
/**
 * @begin dynamic-material-parameter-roundtrip
 * @summary Statements snippet locating primitive components on tagged actors, creating a UMaterialInstanceDynamic, and verifying scalar and vector parameter round-trips.
 * @topic CodeMode
 */
TArray<AActor> TaggedActors;
GetAllActorsOfClassWithTag(n"CodeModeMaterial", TaggedActors);

int32 UpdatedMaterials = 0;
float32 ObservedRoughness = -1.0f;
float32 ObservedTintR = -1.0f;

for (int32 ActorIndex = 0; ActorIndex < TaggedActors.Num(); ++ActorIndex)
{
	AActor Target = TaggedActors[ActorIndex];
	if (Target == nullptr)
	{
		continue;
	}

	TArray<UPrimitiveComponent> Primitives;
	Target.GetComponentsByClass(Primitives);
	for (int32 PrimIndex = 0; PrimIndex < Primitives.Num(); ++PrimIndex)
	{
		UPrimitiveComponent Prim = Primitives[PrimIndex];
		if (Prim == nullptr || Prim.GetNumMaterials() <= 0)
		{
			continue;
		}

		UMaterialInstanceDynamic DynamicMat = Prim.CreateDynamicMaterialInstance(0);
		if (DynamicMat == nullptr)
		{
			continue;
		}

		DynamicMat.SetScalarParameterValue(n"RoughnessScale", 0.35f);
		DynamicMat.SetVectorParameterValue(n"BaseTint", FLinearColor(0.25f, 0.75f, 0.5f, 1.0f));

		ObservedRoughness = DynamicMat.GetScalarParameterValue(n"RoughnessScale");
		FLinearColor ReadTint = DynamicMat.GetVectorParameterValue(n"BaseTint");
		ObservedTintR = ReadTint.R;
		UpdatedMaterials += 1;
	}
}

Log(f"Updated {UpdatedMaterials} dynamic material instances.");
CodeMode::SetResultJson("{" + f"\"updatedMaterials\":{UpdatedMaterials},\"roughnessScale\":{ObservedRoughness},\"tintR\":{ObservedTintR}" + "}");
/** @end */
/**
 * @begin transient-datatable-and-object-metadata
 * @summary Statements snippet creating a transient UDataTable in the transient package and inspecting its row names and UObject metadata.
 * @topic CodeMode
 */
UObject Created = NewObject(GetTransientPackage(), UDataTable::StaticClass(), n"CodeModeTransientAuditTable", true);
UDataTable TransientTable = Cast<UDataTable>(Created);
if (TransientTable == nullptr)
{
	Throw("Failed to allocate transient UDataTable.");
}

TArray<FName> InitialRows = TransientTable.GetRowNames();
TransientTable.EmptyTable();
TArray<FName> AfterEmptyRows = TransientTable.GetRowNames();

UClass TableClass = TransientTable.GetClass();
FString ClassName = TableClass != nullptr ? f"{TableClass.GetName()}" : "";
Log(f"Inspected transient UDataTable {TransientTable.GetPathName()}.");
CodeMode::SetResultJson("{" + f"\"objectName\":\"{TransientTable.GetName()}\",\"className\":\"{ClassName}\",\"initialRowCount\":{InitialRows.Num()},\"afterEmptyRowCount\":{AfterEmptyRows.Num()}" + "}");
/** @end */
