/**
 * @version v1
 * @summary Editor source code navigation coverage for Nav_DocumentSymbolsOutline.
 * @topic EditorNavigation
 */
/**
 * @begin decl-origin
 * @summary Declaration origin span for Nav_DocumentSymbolsOutline.
 * @topic EditorNavigation
 */
class U/** @range-begin sym_class */NAV_19_Nav_DocumentSy_NavHost/** @range-end sym_class */ : UObject
{
	UPROPERTY()
	int32 /** @point pt_prop */NavValue = 19;
	UFUNCTION()
	int32 /** @range-begin sym_func */ReadNav/** @range-end sym_func */() const { return NavValue; }
}
/** @end */
/**
 * @begin ref-origin
 * @summary Reference resolution span for Nav_DocumentSymbolsOutline.
 * @topic EditorNavigation
 */
namespace NS_NAV_19_Nav_DocumentSy
{
	int32 /** @point pt_ns_fn */ComputeNav(int32 V) { return V + 19; }
}
bool Use_NAV_19_Nav_DocumentSy() { return NS_NAV_19_Nav_DocumentSy::/** @range-begin sym_ref */ComputeNav/** @range-end sym_ref */(7) == 26; }
/** @end */
