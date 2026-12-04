/**
 * @version v1
 * @summary Multi-module import and dependency coverage for ImportCrossModuleContainerElem.
 * @topic MultiModule
 */
/**
 * @begin provider
 * @summary Provider module contract for ImportCrossModuleContainerElem.
 * @topic MultiModule
 */
namespace NS_MM_19_ImportCrossModul
{
	int32 ExportedValue(int32 V) { return V + 19; }
}
bool Run_MM_19_ImportCrossModul_Export() { return NS_MM_19_ImportCrossModul::ExportedValue(10) == 29; }
/** @end */
/**
 * @begin consumer
 * @summary Consumer module usage for ImportCrossModuleContainerElem.
 * @topic MultiModule
 */
struct FMM_19_ImportCrossModul_Shared
{
	int32 Key = 19;
	FString Name = "MM_19_ImportCrossModul";
}
bool Run_MM_19_ImportCrossModul_Consume()
{
	FMM_19_ImportCrossModul_Shared S;
	return S.Key == 19 && S.Name.Len() > 0;
}
/** @end */
/**
 * @begin uclass-link
 * @summary Cross-module UClass reference for ImportCrossModuleContainerElem.
 * @topic MultiModule
 */
class UMM_19_ImportCrossModul_Provider : UObject
{
	UPROPERTY()
	int32 Revision = 19;
	UFUNCTION()
	int32 Query(int32 Scale) const { return Revision * Scale; }
}
bool Run_MM_19_ImportCrossModul_Class() { return UMM_19_ImportCrossModul_Provider::StaticClass() != nullptr; }
/** @end */
