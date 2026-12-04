/**
 * @version v1
 * @summary Multi-module import and dependency coverage for ImportGlobalConstant.
 * @topic MultiModule
 */
/**
 * @begin provider
 * @summary Provider module contract for ImportGlobalConstant.
 * @topic MultiModule
 */
namespace NS_MM_8_ImportGlobalCons
{
	int32 ExportedValue(int32 V) { return V + 8; }
}
bool Run_MM_8_ImportGlobalCons_Export() { return NS_MM_8_ImportGlobalCons::ExportedValue(10) == 18; }
/** @end */
/**
 * @begin consumer
 * @summary Consumer module usage for ImportGlobalConstant.
 * @topic MultiModule
 */
struct FMM_8_ImportGlobalCons_Shared
{
	int32 Key = 8;
	FString Name = "MM_8_ImportGlobalCons";
}
bool Run_MM_8_ImportGlobalCons_Consume()
{
	FMM_8_ImportGlobalCons_Shared S;
	return S.Key == 8 && S.Name.Len() > 0;
}
/** @end */
/**
 * @begin uclass-link
 * @summary Cross-module UClass reference for ImportGlobalConstant.
 * @topic MultiModule
 */
class UMM_8_ImportGlobalCons_Provider : UObject
{
	UPROPERTY()
	int32 Revision = 8;
	UFUNCTION()
	int32 Query(int32 Scale) const { return Revision * Scale; }
}
bool Run_MM_8_ImportGlobalCons_Class() { return UMM_8_ImportGlobalCons_Provider::StaticClass() != nullptr; }
/** @end */
