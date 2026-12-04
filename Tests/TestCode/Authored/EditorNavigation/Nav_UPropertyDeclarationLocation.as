/**
 * @version v1
 * @summary Editor source code navigation coverage for Nav_UPropertyDeclarationLocation.
 * @topic EditorNavigation
 */
/**
 * @begin decl-origin
 * @summary Declaration origin span for Nav_UPropertyDeclarationLocation.
 * @topic EditorNavigation
 */
class U/** @range-begin sym_class */NAV_3_Nav_UPropertyD_NavHost/** @range-end sym_class */ : UObject
{
	UPROPERTY()
	int32 /** @point pt_prop */NavValue = 3;
	UFUNCTION()
	int32 /** @range-begin sym_func */ReadNav/** @range-end sym_func */() const { return NavValue; }
}
/** @end */
/**
 * @begin ref-origin
 * @summary Reference resolution span for Nav_UPropertyDeclarationLocation.
 * @topic EditorNavigation
 */
namespace NS_NAV_3_Nav_UPropertyD
{
	int32 /** @point pt_ns_fn */ComputeNav(int32 V) { return V + 3; }
}
bool Use_NAV_3_Nav_UPropertyD() { return NS_NAV_3_Nav_UPropertyD::/** @range-begin sym_ref */ComputeNav/** @range-end sym_ref */(7) == 10; }
/** @end */
