/**
 * @version v1
 * @summary Multi-module import and dependency coverage for ImportUClassBaseInherit.
 * @topic MultiModule
 */
/**
 * @begin provider
 * @summary Provider module contract for ImportUClassBaseInherit.
 * @topic MultiModule
 */
namespace NS_MM_5_ImportUClassBase
{
	int32 ExportedValue(int32 V) { return V + 5; }
}
bool Run_MM_5_ImportUClassBase_Export() { return NS_MM_5_ImportUClassBase::ExportedValue(10) == 15; }
/** @end */
/**
 * @begin consumer
 * @summary Consumer module usage for ImportUClassBaseInherit.
 * @topic MultiModule
 */
struct FMM_5_ImportUClassBase_Shared
{
	int32 Key = 5;
	FString Name = "MM_5_ImportUClassBase";
}
bool Run_MM_5_ImportUClassBase_Consume()
{
	FMM_5_ImportUClassBase_Shared S;
	return S.Key == 5 && S.Name.Len() > 0;
}
/** @end */
/**
 * @begin uclass-link
 * @summary Cross-module UClass reference for ImportUClassBaseInherit.
 * @topic MultiModule
 */
class UMM_5_ImportUClassBase_Provider : UObject
{
	UPROPERTY()
	int32 Revision = 5;
	UFUNCTION()
	int32 Query(int32 Scale) const { return Revision * Scale; }
}
bool Run_MM_5_ImportUClassBase_Class() { return UMM_5_ImportUClassBase_Provider::StaticClass() != nullptr; }
/** @end */
