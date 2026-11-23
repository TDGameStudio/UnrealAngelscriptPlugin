#include "frontend/AST/as_expr.h"
#include "frontend/AST/as_ast_cast.h"
#include "frontend/AST/as_decl.h"
#include "as_property.h"

BEGIN_AS_NAMESPACE

bool asCanReadMutableHandleSlot(const asCExpr* Expression)
{
	if (!Expression || Expression->GetValueCategory() != asEValueCategory::LValue
		|| !Expression->GetExpressionQualType().IsHandle()) return false;
	while (const auto* Parenthesized = dyn_cast<asCParenExpr>(Expression))
		Expression = Parenthesized->GetSubExpr();
	const auto* Member = dyn_cast<asCMemberExpr>(Expression);
	if (!Member) return false;
	if (const auto* Variable = dyn_cast<asCVarDecl>(Member->GetMember()))
	{
		const asCQualType Declared = Variable->GetResolvedQualType();
		return Declared.IsHandle() && !Declared.IsConst();
	}
	const auto* Property = Member->GetExternalProperty();
	return Property && Property->type.IsObjectHandle() && !Property->type.IsObjectConst();
}

END_AS_NAMESPACE
