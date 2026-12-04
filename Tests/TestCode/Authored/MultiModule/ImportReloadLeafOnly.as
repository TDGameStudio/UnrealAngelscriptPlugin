/**
 * @version v1
 * @summary Multi-module import and dependency coverage for ImportReloadLeafOnly.
 * @topic MultiModule
 */
/**
 * @begin provider
 * @summary Provider module contract for ImportReloadLeafOnly.
 * @topic MultiModule
 */
namespace NS_MM_25_ImportReloadLeaf
{
	int32 ExportedValue(int32 V) { return V + 25; }
}
bool Run_MM_25_ImportReloadLeaf_Export() { return NS_MM_25_ImportReloadLeaf::ExportedValue(10) == 35; }
/** @end */
/**
 * @begin consumer
 * @summary Consumer module usage for ImportReloadLeafOnly.
 * @topic MultiModule
 */
struct FMM_25_ImportReloadLeaf_Shared
{
	int32 Key = 25;
	FString Name = "MM_25_ImportReloadLeaf";
}
bool Run_MM_25_ImportReloadLeaf_Consume()
{
	FMM_25_ImportReloadLeaf_Shared S;
	return S.Key == 25 && S.Name.Len() > 0;
}
/** @end */
/**
 * @begin uclass-link
 * @summary Cross-module UClass reference for ImportReloadLeafOnly.
 * @topic MultiModule
 */
class UMM_25_ImportReloadLeaf_Provider : UObject
{
	UPROPERTY()
	int32 Revision = 25;
	UFUNCTION()
	int32 Query(int32 Scale) const { return Revision * Scale; }
}
bool Run_MM_25_ImportReloadLeaf_Class() { return UMM_25_ImportReloadLeaf_Provider::StaticClass() != nullptr; }
/** @end */
