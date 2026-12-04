/**
 * @version v1
 * @summary Multi-module import and dependency coverage for ImportDeepChainFiveModules.
 * @topic MultiModule
 */
/**
 * @begin provider
 * @summary Provider module contract for ImportDeepChainFiveModules.
 * @topic MultiModule
 */
namespace NS_MM_13_ImportDeepChainF
{
	int32 ExportedValue(int32 V) { return V + 13; }
}
bool Run_MM_13_ImportDeepChainF_Export() { return NS_MM_13_ImportDeepChainF::ExportedValue(10) == 23; }
/** @end */
/**
 * @begin consumer
 * @summary Consumer module usage for ImportDeepChainFiveModules.
 * @topic MultiModule
 */
struct FMM_13_ImportDeepChainF_Shared
{
	int32 Key = 13;
	FString Name = "MM_13_ImportDeepChainF";
}
bool Run_MM_13_ImportDeepChainF_Consume()
{
	FMM_13_ImportDeepChainF_Shared S;
	return S.Key == 13 && S.Name.Len() > 0;
}
/** @end */
/**
 * @begin uclass-link
 * @summary Cross-module UClass reference for ImportDeepChainFiveModules.
 * @topic MultiModule
 */
class UMM_13_ImportDeepChainF_Provider : UObject
{
	UPROPERTY()
	int32 Revision = 13;
	UFUNCTION()
	int32 Query(int32 Scale) const { return Revision * Scale; }
}
bool Run_MM_13_ImportDeepChainF_Class() { return UMM_13_ImportDeepChainF_Provider::StaticClass() != nullptr; }
/** @end */
