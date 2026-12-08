/**
 * @version v1
 * @summary Extracts DatasmithAssetUserData BIM and CAD metadata key-value tags from level actors and validates required schema fields.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:FPropertyBridge
 *
 * extract-dsm-user-data-metadata-tags-to-json
 */
/**
 * @begin extract-dsm-user-data-metadata-tags-to-json
 * @summary Iterates level StaticMeshActors carrying UDatasmithAssetUserData to extract BIM_Category, IFC_Guid, and CAD_Material tags and flag incomplete records.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world available for Datasmith metadata extraction.");
}

TArray<AActor> MeshActors;
GetAllActorsOfClass(AStaticMeshActor::StaticClass(), MeshActors);

int32 ActorsWithUserData = 0;
int32 IncompleteMetadataCount = 0;
TMap<FString, int32> CategoryHistogram;
FJsonArray ExtractedRecords;

for (int32 Index = 0; Index < MeshActors.Num(); ++Index)
{
	AActor Actor = MeshActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	USceneComponent RootComp = Actor.GetRootComponent();
	if (RootComp == nullptr)
	{
		continue;
	}

	TMap<FName, FString> MetaData;
	if (!DatasmithAudit::GetActorMetadata(RootComp, MetaData) || MetaData.Num() == 0)
	{
		continue;
	}

	ActorsWithUserData += 1;
	FString BimCategory;
	FString IfcGuid;
	FString CadMaterial;
	bool bHasCategory = MetaData.Find(FName("BIM_Category"), BimCategory) && !BimCategory.IsEmpty();
	bool bHasGuid = MetaData.Find(FName("IFC_Guid"), IfcGuid) && !IfcGuid.IsEmpty();
	MetaData.Find(FName("CAD_Material"), CadMaterial);

	FString BucketKey = bHasCategory ? BimCategory : "Uncategorized";
	int32 PrevCount = 0;
	if (CategoryHistogram.Find(BucketKey, PrevCount))
	{
		CategoryHistogram[BucketKey] = PrevCount + 1;
	}
	else
	{
		CategoryHistogram.Add(BucketKey, 1);
	}

	bool bIncomplete = !bHasCategory || !bHasGuid;
	if (bIncomplete)
	{
		IncompleteMetadataCount += 1;
	}

	FJsonObject Record;
	Record.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
	Record.SetStringField("bimCategory", BucketKey);
	Record.SetStringField("ifcGuid", IfcGuid);
	Record.SetStringField("cadMaterial", CadMaterial);
	Record.SetNumberField("totalTagCount", MetaData.Num());
	Record.SetBoolField("incompleteSchema", bIncomplete);
	ExtractedRecords.AddObject(Record);
}

FJsonObject HistogramJson;
for (auto& __Pair : CategoryHistogram)
{
	auto CatKey = __Pair.Key;
	auto CatCount = __Pair.Value;
	HistogramJson.SetNumberField(CatKey, CatCount);
}

FJsonObject Report;
Report.SetNumberField("actorsWithUserData", ActorsWithUserData);
Report.SetNumberField("incompleteMetadataCount", IncompleteMetadataCount);
Report.SetObjectField("categoryHistogram", HistogramJson);
Report.SetArrayField("records", ExtractedRecords);

if (IncompleteMetadataCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Datasmith metadata extraction found {} of {} actors missing required BIM_Category or IFC_Guid tags.", IncompleteMetadataCount, ActorsWithUserData);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Datasmith metadata extraction completed cleanly for {} BIM/CAD actors.", ActorsWithUserData);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
