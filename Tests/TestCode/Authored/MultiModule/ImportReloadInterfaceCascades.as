/**
 * @version v1
 * @summary Multi-module import and dependency coverage for ImportReloadInterfaceCascades.
 * @topic MultiModule
 */
/**
 * @begin provider
 * @summary Provider module contract for ImportReloadInterfaceCascades.
 * @topic MultiModule
 */
namespace NS_MM_27_ImportReloadInte
{
	int32 ExportedValue(int32 V) { return V + 27; }
}
bool Run_MM_27_ImportReloadInte_Export() { return NS_MM_27_ImportReloadInte::ExportedValue(10) == 37; }
/** @end */
/**
 * @begin consumer
 * @summary Consumer module usage for ImportReloadInterfaceCascades.
 * @topic MultiModule
 */
struct FMM_27_ImportReloadInte_Shared
{
	int32 Key = 27;
	FString Name = "MM_27_ImportReloadInte";
}
bool Run_MM_27_ImportReloadInte_Consume()
{
	FMM_27_ImportReloadInte_Shared S;
	return S.Key == 27 && S.Name.Len() > 0;
}
/** @end */
/**
 * @begin uclass-link
 * @summary Cross-module UClass reference for ImportReloadInterfaceCascades.
 * @topic MultiModule
 */
class UMM_27_ImportReloadInte_Provider : UObject
{
	UPROPERTY()
	int32 Revision = 27;
	UFUNCTION()
	int32 Query(int32 Scale) const { return Revision * Scale; }
}
bool Run_MM_27_ImportReloadInte_Class() { return UMM_27_ImportReloadInte_Provider::StaticClass() != nullptr; }
/** @end */
