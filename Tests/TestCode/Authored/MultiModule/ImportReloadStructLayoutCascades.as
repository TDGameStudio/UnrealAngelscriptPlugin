/**
 * @version v1
 * @summary Multi-module import and dependency coverage for ImportReloadStructLayoutCascades.
 * @topic MultiModule
 */
/**
 * @begin provider
 * @summary Provider module contract for ImportReloadStructLayoutCascades.
 * @topic MultiModule
 */
namespace NS_MM_28_ImportReloadStru
{
	int32 ExportedValue(int32 V) { return V + 28; }
}
bool Run_MM_28_ImportReloadStru_Export() { return NS_MM_28_ImportReloadStru::ExportedValue(10) == 38; }
/** @end */
/**
 * @begin consumer
 * @summary Consumer module usage for ImportReloadStructLayoutCascades.
 * @topic MultiModule
 */
struct FMM_28_ImportReloadStru_Shared
{
	int32 Key = 28;
	FString Name = "MM_28_ImportReloadStru";
}
bool Run_MM_28_ImportReloadStru_Consume()
{
	FMM_28_ImportReloadStru_Shared S;
	return S.Key == 28 && S.Name.Len() > 0;
}
/** @end */
/**
 * @begin uclass-link
 * @summary Cross-module UClass reference for ImportReloadStructLayoutCascades.
 * @topic MultiModule
 */
class UMM_28_ImportReloadStru_Provider : UObject
{
	UPROPERTY()
	int32 Revision = 28;
	UFUNCTION()
	int32 Query(int32 Scale) const { return Revision * Scale; }
}
bool Run_MM_28_ImportReloadStru_Class() { return UMM_28_ImportReloadStru_Provider::StaticClass() != nullptr; }
/** @end */
