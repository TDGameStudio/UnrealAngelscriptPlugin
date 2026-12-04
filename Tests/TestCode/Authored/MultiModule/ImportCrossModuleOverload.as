/**
 * @version v1
 * @summary Multi-module import and dependency coverage for ImportCrossModuleOverload.
 * @topic MultiModule
 */
/**
 * @begin provider
 * @summary Provider module contract for ImportCrossModuleOverload.
 * @topic MultiModule
 */
namespace NS_MM_20_ImportCrossModul
{
	int32 ExportedValue(int32 V) { return V + 20; }
}
bool Run_MM_20_ImportCrossModul_Export() { return NS_MM_20_ImportCrossModul::ExportedValue(10) == 30; }
/** @end */
/**
 * @begin consumer
 * @summary Consumer module usage for ImportCrossModuleOverload.
 * @topic MultiModule
 */
struct FMM_20_ImportCrossModul_Shared
{
	int32 Key = 20;
	FString Name = "MM_20_ImportCrossModul";
}
bool Run_MM_20_ImportCrossModul_Consume()
{
	FMM_20_ImportCrossModul_Shared S;
	return S.Key == 20 && S.Name.Len() > 0;
}
/** @end */
/**
 * @begin uclass-link
 * @summary Cross-module UClass reference for ImportCrossModuleOverload.
 * @topic MultiModule
 */
class UMM_20_ImportCrossModul_Provider : UObject
{
	UPROPERTY()
	int32 Revision = 20;
	UFUNCTION()
	int32 Query(int32 Scale) const { return Revision * Scale; }
}
bool Run_MM_20_ImportCrossModul_Class() { return UMM_20_ImportCrossModul_Provider::StaticClass() != nullptr; }
/** @end */
