/**
 * @version v1
 * @summary Multi-module import and dependency coverage for ImportCrossModuleRpcStruct.
 * @topic MultiModule
 */
/**
 * @begin provider
 * @summary Provider module contract for ImportCrossModuleRpcStruct.
 * @topic MultiModule
 */
namespace NS_MM_18_ImportCrossModul
{
	int32 ExportedValue(int32 V) { return V + 18; }
}
bool Run_MM_18_ImportCrossModul_Export() { return NS_MM_18_ImportCrossModul::ExportedValue(10) == 28; }
/** @end */
/**
 * @begin consumer
 * @summary Consumer module usage for ImportCrossModuleRpcStruct.
 * @topic MultiModule
 */
struct FMM_18_ImportCrossModul_Shared
{
	int32 Key = 18;
	FString Name = "MM_18_ImportCrossModul";
}
bool Run_MM_18_ImportCrossModul_Consume()
{
	FMM_18_ImportCrossModul_Shared S;
	return S.Key == 18 && S.Name.Len() > 0;
}
/** @end */
/**
 * @begin uclass-link
 * @summary Cross-module UClass reference for ImportCrossModuleRpcStruct.
 * @topic MultiModule
 */
class UMM_18_ImportCrossModul_Provider : UObject
{
	UPROPERTY()
	int32 Revision = 18;
	UFUNCTION()
	int32 Query(int32 Scale) const { return Revision * Scale; }
}
bool Run_MM_18_ImportCrossModul_Class() { return UMM_18_ImportCrossModul_Provider::StaticClass() != nullptr; }
/** @end */
