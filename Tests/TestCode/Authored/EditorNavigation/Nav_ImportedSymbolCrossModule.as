/**
 * @version v1
 * @summary Editor source code navigation coverage for Nav_ImportedSymbolCrossModule.
 * @topic EditorNavigation
 */
/**
 * @begin decl-origin
 * @summary Declaration origin span for Nav_ImportedSymbolCrossModule.
 * @topic EditorNavigation
 */
class U/** @range-begin sym_class */NAV_14_Nav_ImportedSy_NavHost/** @range-end sym_class */ : UObject
{
	UPROPERTY()
	int32 /** @point pt_prop */NavValue = 14;
	UFUNCTION()
	int32 /** @range-begin sym_func */ReadNav/** @range-end sym_func */() const { return NavValue; }
}
/** @end */
/**
 * @begin ref-origin
 * @summary Reference resolution span for Nav_ImportedSymbolCrossModule.
 * @topic EditorNavigation
 */
namespace NS_NAV_14_Nav_ImportedSy
{
	int32 /** @point pt_ns_fn */ComputeNav(int32 V) { return V + 14; }
}
bool Use_NAV_14_Nav_ImportedSy() { return NS_NAV_14_Nav_ImportedSy::/** @range-begin sym_ref */ComputeNav/** @range-end sym_ref */(7) == 21; }
/** @end */
