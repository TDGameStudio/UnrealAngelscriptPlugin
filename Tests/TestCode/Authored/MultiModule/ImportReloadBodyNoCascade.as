/**
 * @version v1
 * @summary Multi-module import and dependency coverage for ImportReloadBodyNoCascade.
 * @topic MultiModule
 */
/**
 * @begin provider
 * @summary Provider module contract for ImportReloadBodyNoCascade.
 * @topic MultiModule
 */
namespace NS_MM_29_ImportReloadBody
{
	int32 ExportedValue(int32 V) { return V + 29; }
}
bool Run_MM_29_ImportReloadBody_Export() { return NS_MM_29_ImportReloadBody::ExportedValue(10) == 39; }
/** @end */
/**
 * @begin consumer
 * @summary Consumer module usage for ImportReloadBodyNoCascade.
 * @topic MultiModule
 */
struct FMM_29_ImportReloadBody_Shared
{
	int32 Key = 29;
	FString Name = "MM_29_ImportReloadBody";
}
bool Run_MM_29_ImportReloadBody_Consume()
{
	FMM_29_ImportReloadBody_Shared S;
	return S.Key == 29 && S.Name.Len() > 0;
}
/** @end */
/**
 * @begin uclass-link
 * @summary Cross-module UClass reference for ImportReloadBodyNoCascade.
 * @topic MultiModule
 */
class UMM_29_ImportReloadBody_Provider : UObject
{
	UPROPERTY()
	int32 Revision = 29;
	UFUNCTION()
	int32 Query(int32 Scale) const { return Revision * Scale; }
}
bool Run_MM_29_ImportReloadBody_Class() { return UMM_29_ImportReloadBody_Provider::StaticClass() != nullptr; }
/** @end */
