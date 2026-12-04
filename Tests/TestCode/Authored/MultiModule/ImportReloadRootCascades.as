/**
 * @version v1
 * @summary Multi-module import and dependency coverage for ImportReloadRootCascades.
 * @topic MultiModule
 */
/**
 * @begin provider
 * @summary Provider module contract for ImportReloadRootCascades.
 * @topic MultiModule
 */
namespace NS_MM_26_ImportReloadRoot
{
	int32 ExportedValue(int32 V) { return V + 26; }
}
bool Run_MM_26_ImportReloadRoot_Export() { return NS_MM_26_ImportReloadRoot::ExportedValue(10) == 36; }
/** @end */
/**
 * @begin consumer
 * @summary Consumer module usage for ImportReloadRootCascades.
 * @topic MultiModule
 */
struct FMM_26_ImportReloadRoot_Shared
{
	int32 Key = 26;
	FString Name = "MM_26_ImportReloadRoot";
}
bool Run_MM_26_ImportReloadRoot_Consume()
{
	FMM_26_ImportReloadRoot_Shared S;
	return S.Key == 26 && S.Name.Len() > 0;
}
/** @end */
/**
 * @begin uclass-link
 * @summary Cross-module UClass reference for ImportReloadRootCascades.
 * @topic MultiModule
 */
class UMM_26_ImportReloadRoot_Provider : UObject
{
	UPROPERTY()
	int32 Revision = 26;
	UFUNCTION()
	int32 Query(int32 Scale) const { return Revision * Scale; }
}
bool Run_MM_26_ImportReloadRoot_Class() { return UMM_26_ImportReloadRoot_Provider::StaticClass() != nullptr; }
/** @end */
