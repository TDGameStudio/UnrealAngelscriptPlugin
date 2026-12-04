/**
 * @version v1
 * @summary Multi-module import and dependency coverage for ImportMultipleFunctions.
 * @topic MultiModule
 */
/**
 * @begin provider
 * @summary Provider module contract for ImportMultipleFunctions.
 * @topic MultiModule
 */
namespace NS_MM_2_ImportMultipleFu
{
	int32 ExportedValue(int32 V) { return V + 2; }
}
bool Run_MM_2_ImportMultipleFu_Export() { return NS_MM_2_ImportMultipleFu::ExportedValue(10) == 12; }
/** @end */
/**
 * @begin consumer
 * @summary Consumer module usage for ImportMultipleFunctions.
 * @topic MultiModule
 */
struct FMM_2_ImportMultipleFu_Shared
{
	int32 Key = 2;
	FString Name = "MM_2_ImportMultipleFu";
}
bool Run_MM_2_ImportMultipleFu_Consume()
{
	FMM_2_ImportMultipleFu_Shared S;
	return S.Key == 2 && S.Name.Len() > 0;
}
/** @end */
/**
 * @begin uclass-link
 * @summary Cross-module UClass reference for ImportMultipleFunctions.
 * @topic MultiModule
 */
class UMM_2_ImportMultipleFu_Provider : UObject
{
	UPROPERTY()
	int32 Revision = 2;
	UFUNCTION()
	int32 Query(int32 Scale) const { return Revision * Scale; }
}
bool Run_MM_2_ImportMultipleFu_Class() { return UMM_2_ImportMultipleFu_Provider::StaticClass() != nullptr; }
/** @end */
