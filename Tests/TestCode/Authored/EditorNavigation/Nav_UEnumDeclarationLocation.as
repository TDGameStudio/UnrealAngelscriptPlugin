/**
 * @version v1
 * @summary Editor source code navigation coverage for Nav_UEnumDeclarationLocation.
 * @topic EditorNavigation
 */
/**
 * @begin decl-origin
 * @summary Declaration origin span for Nav_UEnumDeclarationLocation.
 * @topic EditorNavigation
 */
class U/** @range-begin sym_class */NAV_5_Nav_UEnumDecla_NavHost/** @range-end sym_class */ : UObject
{
	UPROPERTY()
	int32 /** @point pt_prop */NavValue = 5;
	UFUNCTION()
	int32 /** @range-begin sym_func */ReadNav/** @range-end sym_func */() const { return NavValue; }
}
/** @end */
/**
 * @begin ref-origin
 * @summary Reference resolution span for Nav_UEnumDeclarationLocation.
 * @topic EditorNavigation
 */
namespace NS_NAV_5_Nav_UEnumDecla
{
	int32 /** @point pt_ns_fn */ComputeNav(int32 V) { return V + 5; }
}
bool Use_NAV_5_Nav_UEnumDecla() { return NS_NAV_5_Nav_UEnumDecla::/** @range-begin sym_ref */ComputeNav/** @range-end sym_ref */(7) == 12; }
/** @end */
