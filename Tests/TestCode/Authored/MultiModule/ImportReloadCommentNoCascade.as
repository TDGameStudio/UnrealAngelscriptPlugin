/**
 * @version v1
 * @summary Multi-module import and dependency coverage for ImportReloadCommentNoCascade.
 * @topic MultiModule
 */
/**
 * @begin provider
 * @summary Provider module contract for ImportReloadCommentNoCascade.
 * @topic MultiModule
 */
namespace NS_MM_30_ImportReloadComm
{
	int32 ExportedValue(int32 V) { return V + 30; }
}
bool Run_MM_30_ImportReloadComm_Export() { return NS_MM_30_ImportReloadComm::ExportedValue(10) == 40; }
/** @end */
/**
 * @begin consumer
 * @summary Consumer module usage for ImportReloadCommentNoCascade.
 * @topic MultiModule
 */
struct FMM_30_ImportReloadComm_Shared
{
	int32 Key = 30;
	FString Name = "MM_30_ImportReloadComm";
}
bool Run_MM_30_ImportReloadComm_Consume()
{
	FMM_30_ImportReloadComm_Shared S;
	return S.Key == 30 && S.Name.Len() > 0;
}
/** @end */
/**
 * @begin uclass-link
 * @summary Cross-module UClass reference for ImportReloadCommentNoCascade.
 * @topic MultiModule
 */
class UMM_30_ImportReloadComm_Provider : UObject
{
	UPROPERTY()
	int32 Revision = 30;
	UFUNCTION()
	int32 Query(int32 Scale) const { return Revision * Scale; }
}
bool Run_MM_30_ImportReloadComm_Class() { return UMM_30_ImportReloadComm_Provider::StaticClass() != nullptr; }
/** @end */
