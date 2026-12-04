/**
 * @version v1
 * @summary Editor source code navigation coverage for Nav_UClassDeclarationLocation.
 * @topic EditorNavigation
 */
/**
 * @begin decl-origin
 * @summary Declaration origin span for Nav_UClassDeclarationLocation.
 * @topic EditorNavigation
 */
class U/** @range-begin sym_class */NAV_1_Nav_UClassDecl_NavHost/** @range-end sym_class */ : UObject
{
	UPROPERTY()
	int32 /** @point pt_prop */NavValue = 1;
	UFUNCTION()
	int32 /** @range-begin sym_func */ReadNav/** @range-end sym_func */() const { return NavValue; }
}
/** @end */
/**
 * @begin ref-origin
 * @summary Reference resolution span for Nav_UClassDeclarationLocation.
 * @topic EditorNavigation
 */
namespace NS_NAV_1_Nav_UClassDecl
{
	int32 /** @point pt_ns_fn */ComputeNav(int32 V) { return V + 1; }
}
bool Use_NAV_1_Nav_UClassDecl() { return NS_NAV_1_Nav_UClassDecl::/** @range-begin sym_ref */ComputeNav/** @range-end sym_ref */(7) == 8; }
/** @end */
