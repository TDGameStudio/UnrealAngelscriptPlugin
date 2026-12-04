/**
 * @version v1
 * @summary Multi-module import and dependency coverage for ImportUInterfaceImplement.
 * @topic MultiModule
 */
/**
 * @begin provider
 * @summary Provider module contract for ImportUInterfaceImplement.
 * @topic MultiModule
 */
namespace NS_MM_6_ImportUInterface
{
	int32 ExportedValue(int32 V) { return V + 6; }
}
bool Run_MM_6_ImportUInterface_Export() { return NS_MM_6_ImportUInterface::ExportedValue(10) == 16; }
/** @end */
/**
 * @begin consumer
 * @summary Consumer module usage for ImportUInterfaceImplement.
 * @topic MultiModule
 */
struct FMM_6_ImportUInterface_Shared
{
	int32 Key = 6;
	FString Name = "MM_6_ImportUInterface";
}
bool Run_MM_6_ImportUInterface_Consume()
{
	FMM_6_ImportUInterface_Shared S;
	return S.Key == 6 && S.Name.Len() > 0;
}
/** @end */
/**
 * @begin uclass-link
 * @summary Cross-module UClass reference for ImportUInterfaceImplement.
 * @topic MultiModule
 */
class UMM_6_ImportUInterface_Provider : UObject
{
	UPROPERTY()
	int32 Revision = 6;
	UFUNCTION()
	int32 Query(int32 Scale) const { return Revision * Scale; }
}
bool Run_MM_6_ImportUInterface_Class() { return UMM_6_ImportUInterface_Provider::StaticClass() != nullptr; }
/** @end */
