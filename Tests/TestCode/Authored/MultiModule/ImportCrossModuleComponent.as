/**
 * @version v1
 * @summary Multi-module import and dependency coverage for ImportCrossModuleComponent.
 * @topic MultiModule
 */
/**
 * @begin provider
 * @summary Provider module contract for ImportCrossModuleComponent.
 * @topic MultiModule
 */
namespace NS_MM_15_ImportCrossModul
{
	int32 ExportedValue(int32 V) { return V + 15; }
}
bool Run_MM_15_ImportCrossModul_Export() { return NS_MM_15_ImportCrossModul::ExportedValue(10) == 25; }
/** @end */
/**
 * @begin consumer
 * @summary Consumer module usage for ImportCrossModuleComponent.
 * @topic MultiModule
 */
struct FMM_15_ImportCrossModul_Shared
{
	int32 Key = 15;
	FString Name = "MM_15_ImportCrossModul";
}
bool Run_MM_15_ImportCrossModul_Consume()
{
	FMM_15_ImportCrossModul_Shared S;
	return S.Key == 15 && S.Name.Len() > 0;
}
/** @end */
/**
 * @begin uclass-link
 * @summary Cross-module UClass reference for ImportCrossModuleComponent.
 * @topic MultiModule
 */
class UMM_15_ImportCrossModul_Provider : UObject
{
	UPROPERTY()
	int32 Revision = 15;
	UFUNCTION()
	int32 Query(int32 Scale) const { return Revision * Scale; }
}
bool Run_MM_15_ImportCrossModul_Class() { return UMM_15_ImportCrossModul_Provider::StaticClass() != nullptr; }
/** @end */
