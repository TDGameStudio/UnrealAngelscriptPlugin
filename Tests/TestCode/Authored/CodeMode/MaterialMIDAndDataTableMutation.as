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
GetAllActorsOfClassWithTag(FName("CodeModeMaterial"), TaggedActors);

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

		DynamicMat.SetScalarParameterValue(FName("RoughnessScale"), 0.35f);
		DynamicMat.SetVectorParameterValue(FName("BaseTint"), FLinearColor(0.25f, 0.75f, 0.5f, 1.0f));

		ObservedRoughness = DynamicMat.GetScalarParameterValue(FName("RoughnessScale"));
		FLinearColor ReadTint = DynamicMat.GetVectorParameterValue(FName("BaseTint"));
		ObservedTintR = ReadTint.R;
		UpdatedMaterials += 1;
	}
}

UE_LOGFMT(LogAngelscript, Log, "Updated {} dynamic material instances.", UpdatedMaterials);
CodeMode::SetResultJson("{" + FString::Format("\"updatedMaterials\":{},\"roughnessScale\":{},\"tintR\":{}", UpdatedMaterials, ObservedRoughness, ObservedTintR) + "}");
/** @end */
/**
 * @begin transient-datatable-and-object-metadata
 * @summary Statements snippet creating a transient UDataTable in the transient package and inspecting its row names and UObject metadata.
 * @topic CodeMode
 */
UObject Created = NewObject(GetTransientPackage(), UDataTable::StaticClass(), FName("CodeModeTransientAuditTable"), true);
UDataTable TransientTable = Cast<UDataTable>(Created);
if (TransientTable == nullptr)
{
	Throw("Failed to allocate transient UDataTable.");
}

TArray<FName> InitialRows = TransientTable.GetRowNames();
TransientTable.EmptyTable();
TArray<FName> AfterEmptyRows = TransientTable.GetRowNames();

UClass TableClass = TransientTable.GetClass();
FString ClassName = TableClass != nullptr ? FString::Format("{}", TableClass.GetName()) : "";
UE_LOGFMT(LogAngelscript, Log, "Inspected transient UDataTable {}.", TransientTable.GetPathName());
CodeMode::SetResultJson("{" + FString::Format("\"objectName\":\"{}\",\"className\":\"{}\",\"initialRowCount\":{},\"afterEmptyRowCount\":{}", TransientTable.GetName(), ClassName, InitialRows.Num(), AfterEmptyRows.Num()) + "}");
/** @end */
