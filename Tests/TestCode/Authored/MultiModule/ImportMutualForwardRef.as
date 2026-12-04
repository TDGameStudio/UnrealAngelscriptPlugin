/**
 * @version v1
 * @summary Multi-module import and dependency coverage for ImportMutualForwardRef.
 * @topic MultiModule
 */
/**
 * @begin provider
 * @summary Provider module contract for ImportMutualForwardRef.
 * @topic MultiModule
 */
namespace NS_MM_14_ImportMutualForw
{
	int32 ExportedValue(int32 V) { return V + 14; }
}
bool Run_MM_14_ImportMutualForw_Export() { return NS_MM_14_ImportMutualForw::ExportedValue(10) == 24; }
/** @end */
/**
 * @begin consumer
 * @summary Consumer module usage for ImportMutualForwardRef.
 * @topic MultiModule
 */
struct FMM_14_ImportMutualForw_Shared
{
	int32 Key = 14;
	FString Name = "MM_14_ImportMutualForw";
}
bool Run_MM_14_ImportMutualForw_Consume()
{
	FMM_14_ImportMutualForw_Shared S;
	return S.Key == 14 && S.Name.Len() > 0;
}
/** @end */
/**
 * @begin uclass-link
 * @summary Cross-module UClass reference for ImportMutualForwardRef.
 * @topic MultiModule
 */
class UMM_14_ImportMutualForw_Provider : UObject
{
	UPROPERTY()
	int32 Revision = 14;
	UFUNCTION()
	int32 Query(int32 Scale) const { return Revision * Scale; }
}
bool Run_MM_14_ImportMutualForw_Class() { return UMM_14_ImportMutualForw_Provider::StaticClass() != nullptr; }
/** @end */
