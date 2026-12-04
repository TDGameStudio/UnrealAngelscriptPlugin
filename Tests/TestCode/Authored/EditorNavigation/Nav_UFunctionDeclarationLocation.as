/**
 * @version v1
 * @summary Editor source code navigation coverage for Nav_UFunctionDeclarationLocation.
 * @topic EditorNavigation
 */
/**
 * @begin decl-origin
 * @summary Declaration origin span for Nav_UFunctionDeclarationLocation.
 * @topic EditorNavigation
 */
class U/** @range-begin sym_class */NAV_2_Nav_UFunctionD_NavHost/** @range-end sym_class */ : UObject
{
	UPROPERTY()
	int32 /** @point pt_prop */NavValue = 2;
	UFUNCTION()
	int32 /** @range-begin sym_func */ReadNav/** @range-end sym_func */() const { return NavValue; }
}
/** @end */
/**
 * @begin ref-origin
 * @summary Reference resolution span for Nav_UFunctionDeclarationLocation.
 * @topic EditorNavigation
 */
namespace NS_NAV_2_Nav_UFunctionD
{
	int32 /** @point pt_ns_fn */ComputeNav(int32 V) { return V + 2; }
}
bool Use_NAV_2_Nav_UFunctionD() { return NS_NAV_2_Nav_UFunctionD::/** @range-begin sym_ref */ComputeNav/** @range-end sym_ref */(7) == 9; }
/** @end */
