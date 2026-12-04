/**
 * @version v1
 * @summary Multi-module import and dependency coverage for ImportSingleFreeFunction.
 * @topic MultiModule
 */
/**
 * @begin provider
 * @summary Provider module contract for ImportSingleFreeFunction.
 * @topic MultiModule
 */
namespace NS_MM_1_ImportSingleFree
{
	int32 ExportedValue(int32 V) { return V + 1; }
}
bool Run_MM_1_ImportSingleFree_Export() { return NS_MM_1_ImportSingleFree::ExportedValue(10) == 11; }
/** @end */
/**
 * @begin consumer
 * @summary Consumer module usage for ImportSingleFreeFunction.
 * @topic MultiModule
 */
struct FMM_1_ImportSingleFree_Shared
{
	int32 Key = 1;
	FString Name = "MM_1_ImportSingleFree";
}
bool Run_MM_1_ImportSingleFree_Consume()
{
	FMM_1_ImportSingleFree_Shared S;
	return S.Key == 1 && S.Name.Len() > 0;
}
/** @end */
/**
 * @begin uclass-link
 * @summary Cross-module UClass reference for ImportSingleFreeFunction.
 * @topic MultiModule
 */
class UMM_1_ImportSingleFree_Provider : UObject
{
	UPROPERTY()
	int32 Revision = 1;
	UFUNCTION()
	int32 Query(int32 Scale) const { return Revision * Scale; }
}
bool Run_MM_1_ImportSingleFree_Class() { return UMM_1_ImportSingleFree_Provider::StaticClass() != nullptr; }
/** @end */
