/**
 * @version v1
 * @summary Multi-module import and dependency coverage for ImportCrossModuleDataAsset.
 * @topic MultiModule
 */
/**
 * @begin provider
 * @summary Provider module contract for ImportCrossModuleDataAsset.
 * @topic MultiModule
 */
namespace NS_MM_16_ImportCrossModul
{
	int32 ExportedValue(int32 V) { return V + 16; }
}
bool Run_MM_16_ImportCrossModul_Export() { return NS_MM_16_ImportCrossModul::ExportedValue(10) == 26; }
/** @end */
/**
 * @begin consumer
 * @summary Consumer module usage for ImportCrossModuleDataAsset.
 * @topic MultiModule
 */
struct FMM_16_ImportCrossModul_Shared
{
	int32 Key = 16;
	FString Name = "MM_16_ImportCrossModul";
}
bool Run_MM_16_ImportCrossModul_Consume()
{
	FMM_16_ImportCrossModul_Shared S;
	return S.Key == 16 && S.Name.Len() > 0;
}
/** @end */
/**
 * @begin uclass-link
 * @summary Cross-module UClass reference for ImportCrossModuleDataAsset.
 * @topic MultiModule
 */
class UMM_16_ImportCrossModul_Provider : UObject
{
	UPROPERTY()
	int32 Revision = 16;
	UFUNCTION()
	int32 Query(int32 Scale) const { return Revision * Scale; }
}
bool Run_MM_16_ImportCrossModul_Class() { return UMM_16_ImportCrossModul_Provider::StaticClass() != nullptr; }
/** @end */
