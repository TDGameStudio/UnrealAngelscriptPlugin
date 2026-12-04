/**
 * @version v1
 * @summary Editor source code navigation coverage for Nav_WorkspaceSymbolSearch.
 * @topic EditorNavigation
 */
/**
 * @begin decl-origin
 * @summary Declaration origin span for Nav_WorkspaceSymbolSearch.
 * @topic EditorNavigation
 */
class U/** @range-begin sym_class */NAV_20_Nav_WorkspaceS_NavHost/** @range-end sym_class */ : UObject
{
	UPROPERTY()
	int32 /** @point pt_prop */NavValue = 20;
	UFUNCTION()
	int32 /** @range-begin sym_func */ReadNav/** @range-end sym_func */() const { return NavValue; }
}
/** @end */
/**
 * @begin ref-origin
 * @summary Reference resolution span for Nav_WorkspaceSymbolSearch.
 * @topic EditorNavigation
 */
namespace NS_NAV_20_Nav_WorkspaceS
{
	int32 /** @point pt_ns_fn */ComputeNav(int32 V) { return V + 20; }
}
bool Use_NAV_20_Nav_WorkspaceS() { return NS_NAV_20_Nav_WorkspaceS::/** @range-begin sym_ref */ComputeNav/** @range-end sym_ref */(7) == 27; }
/** @end */
