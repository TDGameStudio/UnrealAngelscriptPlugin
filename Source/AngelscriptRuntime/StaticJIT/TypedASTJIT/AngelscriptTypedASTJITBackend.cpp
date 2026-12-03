#include "StaticJIT/TypedASTJIT/AngelscriptTypedASTJITBackend.h"

#if AS_CAN_GENERATE_JIT

#include "Hash/Blake3.h"
#include "AngelscriptDescriptors.h"
#include "StaticJIT/AngelscriptStaticJITGenerator.h"
#include "StaticJIT/TypedASTJIT/AngelscriptTypedASTJITExecutionProfile.h"
#include "StaticJIT/TypedASTJIT/AngelscriptTypedASTJITModel.h"

#include "StartAngelscriptHeaders.h"
#include "as_objecttype.h"
#include "as_scriptengine.h"
#include "as_scriptfunction.h"
#include "frontend/AST/as_ast_cast.h"
#include "frontend/AST/as_decl.h"
#include "frontend/AST/as_expr.h"
#include "frontend/AST/as_stmt.h"
#include "frontend/AST/as_type.h"
#include "frontend/Compile/as_compilation_session.h"
#include "EndAngelscriptHeaders.h"

#include <cmath>

// Defined in AngelscriptBytecodeJIT.cpp (StaticJIT backend registry singleton).
FAngelscriptStaticJITBackendRegistry& GetAngelscriptStaticJITBackendRegistry();

namespace AngelscriptTypedASTJIT_Private
{
	static FAngelscriptHash256 HashUtf8Domain(const ANSICHAR* Domain, const FString& Payload)
	{
		FBlake3 Hasher;
		Hasher.Update(Domain, FCStringAnsi::Strlen(Domain) + 1);
		FTCHARToUTF8 Utf8(*Payload);
		if (Utf8.Length() > 0)
		{
			Hasher.Update(Utf8.Get(), Utf8.Length());
		}
		FAngelscriptHash256 Out;
		Out.Value = Hasher.Finalize();
		return Out;
	}

	static bool TrySpellPrimitiveCppType(asEPrimitiveType Primitive, FString& OutType, int32& OutSizeBytes, bool& OutIsSignedInt, bool& OutIsFloat)
	{
		OutIsSignedInt = false;
		OutIsFloat = false;
		switch (Primitive)
		{
		case asEPrimitiveType::Void:
			OutType = TEXT("void");
			OutSizeBytes = 0;
			return true;
		case asEPrimitiveType::Bool:
			OutType = TEXT("bool");
			OutSizeBytes = 1;
			return true;
		case asEPrimitiveType::Int8:
			OutType = TEXT("int8");
			OutSizeBytes = 1;
			OutIsSignedInt = true;
			return true;
		case asEPrimitiveType::Int16:
			OutType = TEXT("int16");
			OutSizeBytes = 2;
			OutIsSignedInt = true;
			return true;
		case asEPrimitiveType::Int32:
			OutType = TEXT("int32");
			OutSizeBytes = 4;
			OutIsSignedInt = true;
			return true;
		case asEPrimitiveType::Int64:
			OutType = TEXT("int64");
			OutSizeBytes = 8;
			OutIsSignedInt = true;
			return true;
		case asEPrimitiveType::UInt8:
			OutType = TEXT("uint8");
			OutSizeBytes = 1;
			return true;
		case asEPrimitiveType::UInt16:
			OutType = TEXT("uint16");
			OutSizeBytes = 2;
			return true;
		case asEPrimitiveType::UInt32:
			OutType = TEXT("uint32");
			OutSizeBytes = 4;
			return true;
		case asEPrimitiveType::UInt64:
			OutType = TEXT("uint64");
			OutSizeBytes = 8;
			return true;
		case asEPrimitiveType::Float32:
			OutType = TEXT("float");
			OutSizeBytes = 4;
			OutIsFloat = true;
			return true;
		case asEPrimitiveType::Float64:
			OutType = TEXT("double");
			OutSizeBytes = 8;
			OutIsFloat = true;
			return true;
		default:
			return false;
		}
	}

	static bool TrySpellDataTypeCpp(const asCDataType& DataType, FString& OutCppType, FString& OutRawParamType, int32& OutStackDWords, bool bAllowVoid)
	{
		if (DataType.IsReference() || DataType.IsObjectHandle() || DataType.IsObject())
		{
			return false;
		}
		if (DataType.IsEnumType())
		{
			const int32 Bytes = DataType.GetSizeInMemoryBytes();
			if (Bytes == 1) { OutCppType = TEXT("uint8"); OutRawParamType = TEXT("asBYTE"); OutStackDWords = 1; return true; }
			if (Bytes == 2) { OutCppType = TEXT("uint16"); OutRawParamType = TEXT("asWORD"); OutStackDWords = 1; return true; }
			if (Bytes == 4) { OutCppType = TEXT("int32"); OutRawParamType = TEXT("asDWORD"); OutStackDWords = 1; return true; }
			if (Bytes == 8) { OutCppType = TEXT("int64"); OutRawParamType = TEXT("asQWORD"); OutStackDWords = 2; return true; }
			return false;
		}
		switch (DataType.GetTokenType())
		{
		case ttVoid:
			if (!bAllowVoid) return false;
			OutCppType = TEXT("void"); OutRawParamType = TEXT("void"); OutStackDWords = 0; return true;
		case ttBool:
			OutCppType = TEXT("bool"); OutRawParamType = TEXT("asBYTE"); OutStackDWords = 1; return true;
		case ttInt8:
			OutCppType = TEXT("int8"); OutRawParamType = TEXT("asBYTE"); OutStackDWords = 1; return true;
		case ttInt16:
			OutCppType = TEXT("int16"); OutRawParamType = TEXT("asWORD"); OutStackDWords = 1; return true;
		case ttInt:
			OutCppType = TEXT("int32"); OutRawParamType = TEXT("asDWORD"); OutStackDWords = 1; return true;
		case ttInt64:
			OutCppType = TEXT("int64"); OutRawParamType = TEXT("asQWORD"); OutStackDWords = 2; return true;
		case ttUInt8:
			OutCppType = TEXT("uint8"); OutRawParamType = TEXT("asBYTE"); OutStackDWords = 1; return true;
		case ttUInt16:
			OutCppType = TEXT("uint16"); OutRawParamType = TEXT("asWORD"); OutStackDWords = 1; return true;
		case ttUInt:
			OutCppType = TEXT("uint32"); OutRawParamType = TEXT("asDWORD"); OutStackDWords = 1; return true;
		case ttUInt64:
			OutCppType = TEXT("uint64"); OutRawParamType = TEXT("asQWORD"); OutStackDWords = 2; return true;
		case ttFloat32:
			OutCppType = TEXT("float"); OutRawParamType = TEXT("float"); OutStackDWords = 1; return true;
		case ttFloat64:
			OutCppType = TEXT("double"); OutRawParamType = TEXT("double"); OutStackDWords = 2; return true;
		default:
			return false;
		}
	}

	static bool TrySpellQualTypeCpp(const asCQualType& QualType, FString& OutCppType, bool bAllowVoid = false)
	{
		if (!QualType.IsValid() || QualType.IsHandle() || QualType.IsReference())
		{
			return false;
		}
		const asCType* Type = QualType.GetType();
		if (Type == nullptr)
		{
			return false;
		}
		if (const asCBuiltinType* Builtin = dyn_cast<asCBuiltinType>(Type))
		{
			int32 SizeBytes = 0;
			bool bSigned = false;
			bool bFloat = false;
			if (Builtin->GetPrimitive() == asEPrimitiveType::Void && !bAllowVoid)
			{
				return false;
			}
			return TrySpellPrimitiveCppType(Builtin->GetPrimitive(), OutCppType, SizeBytes, bSigned, bFloat);
		}
		return false;
	}

	static FString MakeSafeCppIdent(const FString& RawName, uint32 LocalId)
	{
		FString Safe;
		Safe.Reserve(RawName.Len() + 16);
		for (TCHAR Ch : RawName)
		{
			if (FChar::IsAlnum(Ch) || Ch == TEXT('_'))
			{
				Safe.AppendChar(Ch);
			}
			else
			{
				Safe.AppendChar(TEXT('_'));
			}
		}
		if (Safe.IsEmpty())
		{
			Safe = TEXT("v");
		}
		return FString::Printf(TEXT("v_%s_%u"), *Safe, LocalId);
	}

	static FString MakeIndent(int32 Depth)
	{
		FString Out;
		for (int32 i = 0; i < Depth; ++i)
		{
			Out += TEXT("\t");
		}
		return Out;
	}

	static void CollectFunctionDecls(const asCDeclContext* DeclCtx, const FString& CurrentNs, TArray<TPair<FString, const asCFunctionDecl*>>& OutDecls)
	{
		if (DeclCtx == nullptr)
		{
			return;
		}
		for (const asCDecl* Decl : DeclCtx->GetDecls())
		{
			if (Decl == nullptr)
			{
				continue;
			}
			if (const asCFunctionDecl* FnDecl = dyn_cast<asCFunctionDecl>(Decl))
			{
				OutDecls.Emplace(CurrentNs, FnDecl);
			}
			else if (const asCNamespaceDecl* NsDecl = dyn_cast<asCNamespaceDecl>(Decl))
			{
				const FString ChildNs = CurrentNs.IsEmpty()
					? NsDecl->GetName()
					: (CurrentNs + TEXT("::") + NsDecl->GetName());
				CollectFunctionDecls(NsDecl, ChildNs, OutDecls);
			}
		}
	}

	static const asCFunctionDecl* FindMatchingFunctionDecl(
		const asCCompilationSession& Session,
		const asCScriptFunction& ScriptFn)
	{
		if (ScriptFn.objectType != nullptr)
		{
			// Class methods are deferred until object/this lowering is enabled.
			return nullptr;
		}
		const asCTranslationUnitDecl* TU = Session.GetTranslationUnit();
		if (TU == nullptr)
		{
			return nullptr;
		}
		const FString TargetName = UTF8_TO_TCHAR(ScriptFn.GetName());
		const FString TargetNs = ScriptFn.nameSpace != nullptr
			? UTF8_TO_TCHAR(ScriptFn.nameSpace->name.AddressOf())
			: FString();
		const int32 TargetParamCount = static_cast<int32>(ScriptFn.parameterTypes.GetLength());

		TArray<TPair<FString, const asCFunctionDecl*>> AllFns;
		CollectFunctionDecls(TU, FString(), AllFns);

		const asCFunctionDecl* Match = nullptr;
		int32 MatchCount = 0;
		for (const TPair<FString, const asCFunctionDecl*>& Pair : AllFns)
		{
			const asCFunctionDecl* Candidate = Pair.Value;
			if (Candidate == nullptr || Candidate->GetBody() == nullptr)
			{
				continue;
			}
			if (Pair.Key != TargetNs || Candidate->GetName() != TargetName)
			{
				continue;
			}
			if (Candidate->GetParameters().Num() != TargetParamCount)
			{
				continue;
			}
			Match = Candidate;
			++MatchCount;
		}
		return MatchCount == 1 ? Match : nullptr;
	}

	class FTypedASTCppEmitter
	{
	public:
		FTypedASTCppEmitter(
			const FString& InReturnCppType,
			const TMap<const asCVarDecl*, FString>& InParamNames,
			const TMap<const asCFunctionDecl*, FString>& InDirectCallSymbols)
			: ReturnCppType(InReturnCppType)
			, ParamNames(InParamNames)
			, DirectCallSymbols(InDirectCallSymbols)
		{
		}

		bool EmitBody(const asCStmt* BodyStmt, FString& OutCpp, FString& OutReason)
		{
			if (BodyStmt == nullptr)
			{
				OutReason = TEXT("Function has no AST body.");
				return false;
			}
			if (const asCCompoundStmt* Compound = dyn_cast<asCCompoundStmt>(BodyStmt))
			{
				for (const asCStmt* Child : Compound->GetStatements())
				{
					if (!EmitStmt(Child, 1, OutCpp, OutReason))
					{
						return false;
					}
				}
				return true;
			}
			return EmitStmt(BodyStmt, 1, OutCpp, OutReason);
		}

	private:
		FString ReturnCppType;
		const TMap<const asCVarDecl*, FString>& ParamNames;
		const TMap<const asCFunctionDecl*, FString>& DirectCallSymbols;
		TMap<const asCVarDecl*, FString> LocalNames;

		FString ResolveVarName(const asCVarDecl* VarDecl)
		{
			if (const FString* ParamName = ParamNames.Find(VarDecl))
			{
				return *ParamName;
			}
			if (const FString* LocalName = LocalNames.Find(VarDecl))
			{
				return *LocalName;
			}
			const FString Generated = MakeSafeCppIdent(VarDecl->GetName(), VarDecl->GetContextLocalID());
			LocalNames.Add(VarDecl, Generated);
			return Generated;
		}

		FString MakeExceptionReturn(int32 Depth) const
		{
			const FString Ind = MakeIndent(Depth);
			if (ReturnCppType == TEXT("void"))
			{
				return Ind + TEXT("if (UNLIKELY(Execution.bExceptionThrown)) { return; }\n");
			}
			return Ind + TEXT("if (UNLIKELY(Execution.bExceptionThrown)) { return ") + ReturnCppType + TEXT("{}; }\n");
		}

		bool EmitStmt(const asCStmt* Stmt, int32 Depth, FString& Out, FString& OutReason)
		{
			if (Stmt == nullptr)
			{
				return true;
			}
			const FString Ind = MakeIndent(Depth);
			switch (Stmt->GetKind())
			{
			case asEStmtKind::NullStmt:
				Out += Ind + TEXT(";\n");
				return true;

			case asEStmtKind::Compound:
			{
				const asCCompoundStmt* Compound = static_cast<const asCCompoundStmt*>(Stmt);
				Out += Ind + TEXT("{\n");
				for (const asCStmt* Child : Compound->GetStatements())
				{
					if (!EmitStmt(Child, Depth + 1, Out, OutReason))
					{
						return false;
					}
				}
				Out += Ind + TEXT("}\n");
				return true;
			}

			case asEStmtKind::DeclStmt:
			{
				const asCDeclStmt* DeclStmt = static_cast<const asCDeclStmt*>(Stmt);
				const asCVarDecl* Var = DeclStmt->GetDeclaration();
				if (Var == nullptr)
				{
					OutReason = TEXT("DeclStmt missing VarDecl.");
					return false;
				}
				FString VarCppType;
				if (!TrySpellQualTypeCpp(Var->GetResolvedQualType(), VarCppType))
				{
					OutReason = FString::Printf(TEXT("Unsupported local variable type for '%s'."), *Var->GetName());
					return false;
				}
				const FString VarName = ResolveVarName(Var);
				const asCExpr* Init = DeclStmt->GetInitializer();
				if (Init != nullptr)
				{
					FString InitCpp;
					if (!EmitExpr(Init, InitCpp, OutReason))
					{
						return false;
					}
					Out += FString::Printf(TEXT("%s%s %s = (%s)(%s);\n"), *Ind, *VarCppType, *VarName, *VarCppType, *InitCpp);
				}
				else
				{
					Out += FString::Printf(TEXT("%s%s %s = {};\n"), *Ind, *VarCppType, *VarName);
				}
				return true;
			}

			case asEStmtKind::DeclGroupStmt:
			{
				const asCDeclGroupStmt* Group = static_cast<const asCDeclGroupStmt*>(Stmt);
				for (const asCStmt* Child : Group->GetDeclarations())
				{
					if (!EmitStmt(Child, Depth, Out, OutReason))
					{
						return false;
					}
				}
				return true;
			}

			case asEStmtKind::If:
			{
				const asCIfStmt* IfStmt = static_cast<const asCIfStmt*>(Stmt);
				FString CondCpp;
				if (!EmitExpr(IfStmt->GetCondition(), CondCpp, OutReason))
				{
					return false;
				}
				Out += Ind + TEXT("if (") + CondCpp + TEXT(")\n");
				Out += Ind + TEXT("{\n");
				if (!EmitStmt(IfStmt->GetThen(), Depth + 1, Out, OutReason))
				{
					return false;
				}
				Out += Ind + TEXT("}\n");
				if (IfStmt->GetElse() != nullptr)
				{
					Out += Ind + TEXT("else\n");
					Out += Ind + TEXT("{\n");
					if (!EmitStmt(IfStmt->GetElse(), Depth + 1, Out, OutReason))
					{
						return false;
					}
					Out += Ind + TEXT("}\n");
				}
				return true;
			}

			case asEStmtKind::While:
			{
				const asCWhileStmt* WhileStmt = static_cast<const asCWhileStmt*>(Stmt);
				FString CondCpp;
				if (!EmitExpr(WhileStmt->GetCondition(), CondCpp, OutReason))
				{
					return false;
				}
				Out += Ind + TEXT("while (") + CondCpp + TEXT(")\n");
				Out += Ind + TEXT("{\n");
				if (!EmitStmt(WhileStmt->GetBody(), Depth + 1, Out, OutReason))
				{
					return false;
				}
				Out += MakeExceptionReturn(Depth + 1);
				Out += Ind + TEXT("}\n");
				return true;
			}

			case asEStmtKind::Do:
			{
				const asCDoStmt* DoStmt = static_cast<const asCDoStmt*>(Stmt);
				FString CondCpp;
				if (!EmitExpr(DoStmt->GetCondition(), CondCpp, OutReason))
				{
					return false;
				}
				Out += Ind + TEXT("do\n");
				Out += Ind + TEXT("{\n");
				if (!EmitStmt(DoStmt->GetBody(), Depth + 1, Out, OutReason))
				{
					return false;
				}
				Out += MakeExceptionReturn(Depth + 1);
				Out += Ind + TEXT("} while (") + CondCpp + TEXT(");\n");
				return true;
			}

			case asEStmtKind::For:
			{
				const asCForStmt* ForStmt = static_cast<const asCForStmt*>(Stmt);
				Out += Ind + TEXT("{\n");
				for (const asCStmt* InitStmt : ForStmt->GetInitializers())
				{
					if (!EmitStmt(InitStmt, Depth + 1, Out, OutReason))
					{
						return false;
					}
				}
				FString CondCpp = TEXT("true");
				if (ForStmt->GetCondition() != nullptr)
				{
					if (!EmitExpr(ForStmt->GetCondition(), CondCpp, OutReason))
					{
						return false;
					}
				}
				FString IncCpp;
				for (int32 i = 0; i < ForStmt->GetIncrements().Num(); ++i)
				{
					FString OneInc;
					if (!EmitExpr(ForStmt->GetIncrements()[i], OneInc, OutReason))
					{
						return false;
					}
					if (i > 0) IncCpp += TEXT(", ");
					IncCpp += OneInc;
				}
				const FString InnerInd = MakeIndent(Depth + 1);
				Out += InnerInd + TEXT("for (; ") + CondCpp + TEXT("; ") + IncCpp + TEXT(")\n");
				Out += InnerInd + TEXT("{\n");
				if (!EmitStmt(ForStmt->GetBody(), Depth + 2, Out, OutReason))
				{
					return false;
				}
				Out += MakeExceptionReturn(Depth + 2);
				Out += InnerInd + TEXT("}\n");
				Out += Ind + TEXT("}\n");
				return true;
			}

			case asEStmtKind::Switch:
			{
				const asCSwitchStmt* SwitchStmt = static_cast<const asCSwitchStmt*>(Stmt);
				FString SelectorCpp;
				if (!EmitExpr(SwitchStmt->GetSelector(), SelectorCpp, OutReason))
				{
					return false;
				}
				Out += Ind + TEXT("switch (") + SelectorCpp + TEXT(")\n");
				Out += Ind + TEXT("{\n");
				for (const asCSwitchClause* Clause : SwitchStmt->GetClauses())
				{
					if (const asCCaseStmt* CaseStmt = dyn_cast<asCCaseStmt>(Clause))
					{
						if (CaseStmt->HasResolvedValue())
						{
							const uint64 RawBits = static_cast<uint64>(CaseStmt->GetResolvedValueBits());
							if (RawBits <= 0xFFFFFFFFULL)
							{
								Out += FString::Printf(TEXT("%scase %d:\n"), *Ind, static_cast<int32>(static_cast<uint32>(RawBits)));
							}
							else
							{
								Out += FString::Printf(TEXT("%scase %lldLL:\n"), *Ind, static_cast<int64>(RawBits));
							}
						}
						else
						{
							FString LabelCpp;
							if (!EmitExpr(CaseStmt->GetLabel(), LabelCpp, OutReason))
							{
								return false;
							}
							Out += Ind + TEXT("case ") + LabelCpp + TEXT(":\n");
						}
					}
					else if (dyn_cast<asCDefaultStmt>(Clause) != nullptr)
					{
						Out += Ind + TEXT("default:\n");
					}
					else
					{
						OutReason = TEXT("Unknown switch clause kind.");
						return false;
					}
					for (const asCStmt* ClauseStmt : Clause->GetStatements())
					{
						if (!EmitStmt(ClauseStmt, Depth + 1, Out, OutReason))
						{
							return false;
						}
					}
				}
				Out += Ind + TEXT("}\n");
				return true;
			}

			case asEStmtKind::Break:
				Out += Ind + TEXT("break;\n");
				return true;

			case asEStmtKind::Continue:
				Out += Ind + TEXT("continue;\n");
				return true;

			case asEStmtKind::Fallthrough:
				Out += Ind + TEXT("/* fallthrough */\n");
				return true;

			case asEStmtKind::Return:
			{
				const asCReturnStmt* RetStmt = static_cast<const asCReturnStmt*>(Stmt);
				if (RetStmt->GetValue() == nullptr)
				{
					Out += Ind + TEXT("return;\n");
					return true;
				}
				FString ValCpp;
				if (!EmitExpr(RetStmt->GetValue(), ValCpp, OutReason))
				{
					return false;
				}
				Out += FString::Printf(TEXT("%sreturn (%s)(%s);\n"), *Ind, *ReturnCppType, *ValCpp);
				return true;
			}

			default:
				if (const asCExpr* Expr = dyn_cast<asCExpr>(Stmt))
				{
					FString ExprCpp;
					if (!EmitExpr(Expr, ExprCpp, OutReason))
					{
						return false;
					}
					Out += Ind + ExprCpp + TEXT(";\n");
					return true;
				}
				OutReason = FString::Printf(TEXT("Unsupported AST statement kind %u."), static_cast<uint32>(Stmt->GetKind()));
				return false;
			}
		}

		bool EmitExpr(const asCExpr* Expr, FString& Out, FString& OutReason)
		{
			if (Expr == nullptr)
			{
				OutReason = TEXT("Null AST expression.");
				return false;
			}

			switch (Expr->GetKind())
			{
			case asEStmtKind::IntegerLiteral:
			{
				const asCIntegerLiteral* Lit = static_cast<const asCIntegerLiteral*>(Expr);
				FString TypeCpp;
				if (TrySpellQualTypeCpp(Expr->GetExpressionQualType(), TypeCpp))
				{
					if (TypeCpp.StartsWith(TEXT("uint")))
					{
						Out = FString::Printf(TEXT("static_cast<%s>(%lluULL)"), *TypeCpp, Lit->GetUnsignedValue());
					}
					else
					{
						Out = FString::Printf(TEXT("static_cast<%s>(%lldLL)"), *TypeCpp, Lit->GetValue());
					}
				}
				else
				{
					Out = FString::Printf(TEXT("%lldLL"), Lit->GetValue());
				}
				return true;
			}

			case asEStmtKind::BooleanLiteral:
			{
				const asCBooleanLiteral* Lit = static_cast<const asCBooleanLiteral*>(Expr);
				Out = Lit->GetValue() ? TEXT("true") : TEXT("false");
				return true;
			}

			case asEStmtKind::FloatingLiteral:
			{
				const asCFloatingLiteral* Lit = static_cast<const asCFloatingLiteral*>(Expr);
				FString TypeCpp;
				const bool bIsFloat32 = TrySpellQualTypeCpp(Expr->GetExpressionQualType(), TypeCpp) && TypeCpp == TEXT("float");
				if (bIsFloat32)
				{
					Out = FString::Printf(TEXT("static_cast<float>(%.17g)"), Lit->GetValue());
				}
				else
				{
					Out = FString::Printf(TEXT("static_cast<double>(%.17g)"), Lit->GetValue());
				}
				return true;
			}

			case asEStmtKind::NullPtrLiteral:
				Out = TEXT("nullptr");
				return true;

			case asEStmtKind::ParenExpr:
			{
				const asCParenExpr* Paren = static_cast<const asCParenExpr*>(Expr);
				FString Sub;
				if (!EmitExpr(Paren->GetSubExpr(), Sub, OutReason)) return false;
				Out = TEXT("(") + Sub + TEXT(")");
				return true;
			}

			case asEStmtKind::ImplicitCastExpr:
			{
				const asCImplicitCastExpr* Cast = static_cast<const asCImplicitCastExpr*>(Expr);
				FString Sub;
				if (!EmitExpr(Cast->GetOperand(), Sub, OutReason)) return false;
				if (Cast->GetConversionKind() == asEImplicitConversionKind::Numeric)
				{
					FString TargetType;
					if (TrySpellQualTypeCpp(Expr->GetExpressionQualType(), TargetType))
					{
						Out = FString::Printf(TEXT("static_cast<%s>(%s)"), *TargetType, *Sub);
						return true;
					}
				}
				Out = Sub;
				return true;
			}

			case asEStmtKind::ExplicitCastExpr:
			{
				const asCExplicitCastExpr* Cast = static_cast<const asCExplicitCastExpr*>(Expr);
				FString TargetType;
				if (!TrySpellQualTypeCpp(Expr->GetExpressionQualType(), TargetType))
				{
					OutReason = TEXT("Unsupported explicit cast target type.");
					return false;
				}
				FString Sub;
				if (!EmitExpr(Cast->GetOperand(), Sub, OutReason)) return false;
				Out = FString::Printf(TEXT("static_cast<%s>(%s)"), *TargetType, *Sub);
				return true;
			}

			case asEStmtKind::DeclRefExpr:
			{
				const asCDeclRefExpr* Ref = static_cast<const asCDeclRefExpr*>(Expr);
				if (const asCVarDecl* VarDecl = dyn_cast<asCVarDecl>(Ref->GetDecl()))
				{
					if (!ParamNames.Contains(VarDecl) && !LocalNames.Contains(VarDecl))
					{
						OutReason = FString::Printf(TEXT("Global/non-local variable '%s' not yet supported in TypedASTJIT."), *VarDecl->GetName());
						return false;
					}
					Out = ResolveVarName(VarDecl);
					return true;
				}
				if (const asCEnumConstantDecl* EnumConst = dyn_cast<asCEnumConstantDecl>(Ref->GetDecl()))
				{
					Out = FString::Printf(TEXT("static_cast<int32>(%lldLL)"), EnumConst->GetValue());
					return true;
				}
				OutReason = TEXT("Unsupported DeclRefExpr target in TypedASTJIT.");
				return false;
			}

			case asEStmtKind::UnaryOperator:
			{
				const asCUnaryOperator* Un = static_cast<const asCUnaryOperator*>(Expr);
				FString Sub;
				if (!EmitExpr(Un->GetOperand(), Sub, OutReason)) return false;
				switch (Un->GetOperator())
				{
				case asEUnaryOperator::Plus:          Out = TEXT("(+") + Sub + TEXT(")"); return true;
				case asEUnaryOperator::Minus:         Out = TEXT("(-") + Sub + TEXT(")"); return true;
				case asEUnaryOperator::LogicalNot:    Out = TEXT("(!") + Sub + TEXT(")"); return true;
				case asEUnaryOperator::BitwiseNot:    Out = TEXT("(~") + Sub + TEXT(")"); return true;
				case asEUnaryOperator::PreIncrement:  Out = TEXT("(++") + Sub + TEXT(")"); return true;
				case asEUnaryOperator::PreDecrement:  Out = TEXT("(--") + Sub + TEXT(")"); return true;
				case asEUnaryOperator::PostIncrement: Out = TEXT("(") + Sub + TEXT("++)"); return true;
				case asEUnaryOperator::PostDecrement: Out = TEXT("(") + Sub + TEXT("--)"); return true;
				default:
					OutReason = TEXT("Unsupported unary operator.");
					return false;
				}
			}

			case asEStmtKind::BinaryOperator:
			{
				const asCBinaryOperator* Bin = static_cast<const asCBinaryOperator*>(Expr);
				FString Lhs, Rhs;
				if (!EmitExpr(Bin->GetLeft(), Lhs, OutReason)) return false;
				if (!EmitExpr(Bin->GetRight(), Rhs, OutReason)) return false;

				const TCHAR* OpStr = nullptr;
				switch (Bin->GetOperator())
				{
				case asEBinaryOperator::Add: OpStr = TEXT("+"); break;
				case asEBinaryOperator::Subtract: OpStr = TEXT("-"); break;
				case asEBinaryOperator::Multiply: OpStr = TEXT("*"); break;
				case asEBinaryOperator::Divide: OpStr = TEXT("/"); break;
				case asEBinaryOperator::Modulo: OpStr = TEXT("%"); break;
				case asEBinaryOperator::ShiftLeft: OpStr = TEXT("<<"); break;
				case asEBinaryOperator::ShiftRight: OpStr = TEXT(">>"); break;
				case asEBinaryOperator::ShiftRightArithmetic: OpStr = TEXT(">>"); break;
				case asEBinaryOperator::BitwiseAnd: OpStr = TEXT("&"); break;
				case asEBinaryOperator::BitwiseXor: OpStr = TEXT("^"); break;
				case asEBinaryOperator::BitwiseOr: OpStr = TEXT("|"); break;
				case asEBinaryOperator::Less: OpStr = TEXT("<"); break;
				case asEBinaryOperator::Greater: OpStr = TEXT(">"); break;
				case asEBinaryOperator::LessEqual: OpStr = TEXT("<="); break;
				case asEBinaryOperator::GreaterEqual: OpStr = TEXT(">="); break;
				case asEBinaryOperator::Equal: OpStr = TEXT("=="); break;
				case asEBinaryOperator::NotEqual: OpStr = TEXT("!="); break;
				case asEBinaryOperator::LogicalAnd: OpStr = TEXT("&&"); break;
				case asEBinaryOperator::LogicalOr: OpStr = TEXT("||"); break;
				case asEBinaryOperator::LogicalXor:
					Out = FString::Printf(TEXT("(static_cast<bool>(%s) != static_cast<bool>(%s))"), *Lhs, *Rhs);
					return true;
				case asEBinaryOperator::Assign: OpStr = TEXT("="); break;
				case asEBinaryOperator::AddAssign: OpStr = TEXT("+="); break;
				case asEBinaryOperator::SubtractAssign: OpStr = TEXT("-="); break;
				case asEBinaryOperator::MultiplyAssign: OpStr = TEXT("*="); break;
				case asEBinaryOperator::DivideAssign: OpStr = TEXT("/="); break;
				case asEBinaryOperator::ModuloAssign: OpStr = TEXT("%="); break;
				case asEBinaryOperator::ShiftLeftAssign: OpStr = TEXT("<<="); break;
				case asEBinaryOperator::ShiftRightAssign: OpStr = TEXT(">>="); break;
				case asEBinaryOperator::ShiftRightArithmeticAssign: OpStr = TEXT(">>="); break;
				case asEBinaryOperator::BitwiseAndAssign: OpStr = TEXT("&="); break;
				case asEBinaryOperator::BitwiseXorAssign: OpStr = TEXT("^="); break;
				case asEBinaryOperator::BitwiseOrAssign: OpStr = TEXT("|="); break;
				default:
					OutReason = TEXT("Unsupported binary operator.");
					return false;
				}

				// Guard integer division/modulo by zero so TypedASTJIT matches VM exception semantics.
				if (Bin->GetOperator() == asEBinaryOperator::Divide || Bin->GetOperator() == asEBinaryOperator::Modulo)
				{
					FString ResType;
					if (TrySpellQualTypeCpp(Expr->GetExpressionQualType(), ResType)
						&& ResType != TEXT("float") && ResType != TEXT("double"))
					{
						Out = FString::Printf(
							TEXT("([&]() -> %s { const %s _l = (%s)(%s); const %s _r = (%s)(%s); if (_r == 0) { FStaticJITFunction::SetDivByZeroException(Execution); return %s{}; } return static_cast<%s>(_l %s _r); }())"),
							*ResType, *ResType, *ResType, *Lhs, *ResType, *ResType, *Rhs, *ResType, *ResType, OpStr);
						return true;
					}
				}

				Out = FString::Printf(TEXT("(%s %s %s)"), *Lhs, OpStr, *Rhs);
				return true;
			}

			case asEStmtKind::ConditionalOperator:
			{
				const asCConditionalOperator* Cond = static_cast<const asCConditionalOperator*>(Expr);
				FString C, T, F;
				if (!EmitExpr(Cond->GetCondition(), C, OutReason)) return false;
				if (!EmitExpr(Cond->GetTrueExpr(), T, OutReason)) return false;
				if (!EmitExpr(Cond->GetFalseExpr(), F, OutReason)) return false;
				Out = FString::Printf(TEXT("((%s) ? (%s) : (%s))"), *C, *T, *F);
				return true;
			}

			case asEStmtKind::ValueInitExpr:
			{
				FString TypeCpp;
				if (!TrySpellQualTypeCpp(Expr->GetExpressionQualType(), TypeCpp))
				{
					OutReason = TEXT("Unsupported ValueInitExpr type.");
					return false;
				}
				Out = TypeCpp + TEXT("{}");
				return true;
			}

			case asEStmtKind::DefaultArgumentExpr:
			{
				const asCDefaultArgumentExpr* DefArg = static_cast<const asCDefaultArgumentExpr*>(Expr);
				if (DefArg->GetParameter() != nullptr && DefArg->GetParameter()->GetInitializer() != nullptr)
				{
					return EmitExpr(DefArg->GetParameter()->GetInitializer(), Out, OutReason);
				}
				OutReason = TEXT("Unsupported DefaultArgumentExpr in TypedASTJIT.");
				return false;
			}

			case asEStmtKind::CallExpr:
			{
				const asCCallExpr* Call = static_cast<const asCCallExpr*>(Expr);
				const asCDeclRefExpr* CalleeRef = dyn_cast<asCDeclRefExpr>(Call->GetCallee());
				const asCFunctionDecl* CalleeDecl = CalleeRef != nullptr ? dyn_cast<asCFunctionDecl>(CalleeRef->GetDecl()) : nullptr;
				const FString* DirectSym = CalleeDecl != nullptr ? DirectCallSymbols.Find(CalleeDecl) : nullptr;
				if (DirectSym == nullptr)
				{
					OutReason = TEXT("Call target is not an eligible direct TypedASTJIT function.");
					return false;
				}
				FString ArgsCpp = TEXT("Execution");
				for (const asCExpr* Arg : Call->GetArguments())
				{
					FString ArgStr;
					if (!EmitExpr(Arg, ArgStr, OutReason)) return false;
					ArgsCpp += TEXT(", ") + ArgStr;
				}
				Out = FString::Printf(TEXT("%s(%s)"), **DirectSym, *ArgsCpp);
				return true;
			}

			default:
				OutReason = FString::Printf(TEXT("Unsupported AST expression kind %u."), static_cast<uint32>(Expr->GetKind()));
				return false;
			}
		}
	};

	class FTypedASTStaticBackendFactory final : public IAngelscriptStaticJITBackendFactory
	{
	public:
		FAngelscriptStaticJITBackendId GetBackendId() const override
		{
			return FAngelscriptStaticJITBackendId::TypedAST();
		}

		TUniquePtr<IAngelscriptStaticJITBackend> CreateBackend() const override
		{
			return MakeUnique<FAngelscriptTypedASTJIT>();
		}
	};

	static FTypedASTStaticBackendFactory GFactory;
}

FAngelscriptTypedASTJIT::FAngelscriptTypedASTJIT() = default;
FAngelscriptTypedASTJIT::~FAngelscriptTypedASTJIT() = default;

bool FAngelscriptTypedASTJIT::Generate(
	const FAngelscriptStaticJITBackendRequest& Request,
	FAngelscriptStaticJITBackendOutput& OutOutput,
	FString* OutError)
{
	OutOutput = {};
	if (bTaskConsumed)
	{
		OutOutput.Disposition = EAngelscriptStaticJITTaskDisposition::FatalError;
		OutOutput.Detail = TEXT("FAngelscriptTypedASTJIT instance cannot be reused.");
		if (OutError != nullptr) *OutError = OutOutput.Detail;
		return false;
	}
	bTaskConsumed = true;

	// Populate module descriptors matching emitted functions
	TMap<asIScriptModule*, FAngelscriptStableModuleKey> ModuleKeyByScriptModule;
	for (const FAngelscriptStaticJITCompiledFunctionView& FnView : Request.CompiledSourceGraph.Functions)
	{
		const asCScriptFunction* ScriptFn = static_cast<const asCScriptFunction*>(FnView.EngineLocalFunction);
		if (ScriptFn != nullptr && ScriptFn->module != nullptr)
		{
			ModuleKeyByScriptModule.FindOrAdd(ScriptFn->module) = FnView.ModuleKey;
		}
	}
	TMap<FString, FString> VirtualPathByModuleHash;
	for (const FAngelscriptModuleDesc* ModDesc : Request.CompiledSourceGraph.ResolvedModuleDescriptors)
	{
		if (ModDesc == nullptr || ModDesc->ScriptModule == nullptr)
		{
			continue;
		}
		const FAngelscriptStableModuleKey* FoundKey = ModuleKeyByScriptModule.Find(ModDesc->ScriptModule);
		if (FoundKey == nullptr)
		{
			continue;
		}
		FAngelscriptJITGenerationModule& OutMod = OutOutput.Modules.Emplace_GetRef();
		OutMod.ModuleKey = *FoundKey;
		OutMod.CanonicalModuleName = ModDesc->ModuleName;
		OutMod.VirtualSourcePath = (!ModDesc->Code.IsEmpty() && !ModDesc->Code[0].VirtualPath.IsEmpty())
			? ModDesc->Code[0].VirtualPath
			: ModDesc->ModuleName;
		VirtualPathByModuleHash.Add(FoundKey->Hash.ToHexString(), OutMod.VirtualSourcePath);
	}

	// Pre-index eligible direct call symbols within this generation batch
	TMap<const asCFunctionDecl*, FString> DirectCallSymbols;
	struct FResolvedFunctionEntry
	{
		const FAngelscriptStaticJITCompiledFunctionView* View = nullptr;
		const asCFunctionDecl* Decl = nullptr;
		FString ReturnCppType;
		FString ReturnRawType;
		TArray<FString> ParamCppTypes;
		TArray<FString> ParamRawTypes;
		TArray<int32> ParamDWords;
		FString SymbolBase;
		FString RejectionReason;
	};
	TArray<FResolvedFunctionEntry> Resolved;
	Resolved.Reserve(Request.CompiledSourceGraph.Functions.Num());

	for (const FAngelscriptStaticJITCompiledFunctionView& FnView : Request.CompiledSourceGraph.Functions)
	{
		FResolvedFunctionEntry& Entry = Resolved.Emplace_GetRef();
		Entry.View = &FnView;

		const asCScriptFunction* ScriptFn = static_cast<const asCScriptFunction*>(FnView.EngineLocalFunction);
		const asCCompilationSession* Session = static_cast<const asCCompilationSession*>(FnView.SealedAST);
		if (ScriptFn == nullptr || Session == nullptr || !Session->IsASTVerified())
		{
			Entry.RejectionReason = TEXT("Missing verified CompilationSession AST for function.");
			continue;
		}
		Entry.Decl = AngelscriptTypedASTJIT_Private::FindMatchingFunctionDecl(*Session, *ScriptFn);
		if (Entry.Decl == nullptr)
		{
			Entry.RejectionReason = TEXT("Function has no matching top-level/namespace AST FunctionDecl.");
			continue;
		}

		int32 RetDWords = 0;
		if (!AngelscriptTypedASTJIT_Private::TrySpellDataTypeCpp(
			ScriptFn->returnType, Entry.ReturnCppType, Entry.ReturnRawType, RetDWords, /*bAllowVoid=*/true))
		{
			Entry.RejectionReason = TEXT("Return type is not a supported scalar/enum/void type in TypedASTJIT.");
			continue;
		}

		bool bParamsOk = true;
		for (asUINT PIdx = 0; PIdx < ScriptFn->parameterTypes.GetLength(); ++PIdx)
		{
			FString ParamCpp, ParamRaw;
			int32 ParamDW = 0;
			if (!AngelscriptTypedASTJIT_Private::TrySpellDataTypeCpp(
				ScriptFn->parameterTypes[PIdx], ParamCpp, ParamRaw, ParamDW, /*bAllowVoid=*/false))
			{
				Entry.RejectionReason = FString::Printf(TEXT("Parameter %u is not a supported scalar/enum type in TypedASTJIT."), PIdx);
				bParamsOk = false;
				break;
			}
			Entry.ParamCppTypes.Add(ParamCpp);
			Entry.ParamRawTypes.Add(ParamRaw);
			Entry.ParamDWords.Add(ParamDW);
		}
		if (!bParamsOk)
		{
			continue;
		}

		Entry.SymbolBase = FString::Printf(TEXT("ASJIT_%s_%s"),
			*FnView.FunctionKey.Hash.ToHexString(),
			*FnView.ExecutionHash.ToHexString());
		DirectCallSymbols.Add(Entry.Decl, Entry.SymbolBase);
	}

	// Emit each function
	for (const FResolvedFunctionEntry& Entry : Resolved)
	{
		const FAngelscriptStaticJITCompiledFunctionView& FnView = *Entry.View;
		FAngelscriptStaticJITFunctionResult& FnResult = OutOutput.Functions.Emplace_GetRef();
		FnResult.FunctionKey = FnView.FunctionKey;
		FnResult.ActualBackendId = FAngelscriptStaticJITBackendId::TypedAST();

		auto RejectFn = [&](const FString& Reason)
		{
			FnResult.Disposition = EAngelscriptStaticJITFunctionDisposition::Unsupported;
			FnResult.Detail = Reason;
			FAngelscriptStaticJITTypedFunctionDiagnostic Diag;
			Diag.FallbackReason = EAngelscriptTypedASTJITFallbackReason::UnsupportedExpression;
			Diag.Detail = Reason;
			FnResult.TypedDiagnostic = MoveTemp(Diag);
		};

		if (!Entry.RejectionReason.IsEmpty() || Entry.Decl == nullptr)
		{
			RejectFn(Entry.RejectionReason.IsEmpty() ? TEXT("Function not eligible for TypedASTJIT.") : Entry.RejectionReason);
			continue;
		}

		TMap<const asCVarDecl*, FString> ParamNames;
		for (int32 i = 0; i < Entry.Decl->GetParameters().Num(); ++i)
		{
			ParamNames.Add(Entry.Decl->GetParameters()[i], FString::Printf(TEXT("p_%d"), i));
		}

		AngelscriptTypedASTJIT_Private::FTypedASTCppEmitter Emitter(
			Entry.ReturnCppType, ParamNames, DirectCallSymbols);

		FString BodyCpp;
		FString EmitReason;
		if (!Emitter.EmitBody(Entry.Decl->GetBody(), BodyCpp, EmitReason))
		{
			RejectFn(EmitReason);
			continue;
		}

		// Build RawEntry signature + declaration
		FString RawParams = TEXT("FScriptExecution& Execution");
		for (int32 i = 0; i < Entry.ParamCppTypes.Num(); ++i)
		{
			RawParams += FString::Printf(TEXT(", %s p_%d"), *Entry.ParamCppTypes[i], i);
		}

		FString RawDecl = FString::Printf(TEXT("%s %s(%s);"),
			*Entry.ReturnCppType, *Entry.SymbolBase, *RawParams);

		// Build ImplementationTemplate with forward declarations for same-module peers (enables mutual recursion)
		FString Impl;
		for (const FResolvedFunctionEntry& Peer : Resolved)
		{
			if (!Peer.RejectionReason.IsEmpty() || Peer.Decl == nullptr || Peer.SymbolBase.IsEmpty())
			{
				continue;
			}
			if (Peer.View->ModuleKey == FnView.ModuleKey && Peer.SymbolBase != Entry.SymbolBase)
			{
				FString PeerParams = TEXT("FScriptExecution& Execution");
				for (int32 p = 0; p < Peer.ParamCppTypes.Num(); ++p)
				{
					PeerParams += FString::Printf(TEXT(", %s p_%d"), *Peer.ParamCppTypes[p], p);
				}
				Impl += FString::Printf(TEXT("%s %s(%s);\n"), *Peer.ReturnCppType, *Peer.SymbolBase, *PeerParams);
			}
		}
		Impl += TEXT("{RAW_ENTRY_COMMENT}\n");
		Impl += FString::Printf(TEXT("%s {RAW_SYMBOL}(%s)\n{\n"), *Entry.ReturnCppType, *RawParams);
		Impl += TEXT("\t(void)Execution;\n");
		Impl += BodyCpp;
		if (Entry.ReturnCppType != TEXT("void"))
		{
			Impl += FString::Printf(TEXT("\treturn %s{};\n"), *Entry.ReturnCppType);
		}
		Impl += TEXT("}\n");

		if (FnView.bHasVMEntry)
		{
			Impl += TEXT("{VM_ENTRY_COMMENT}\n");
			Impl += TEXT("void {VM_SYMBOL}(FScriptExecution& Execution, asDWORD* l_fp, asQWORD* l_outValue)\n{\n");
			Impl += TEXT("\t(void)l_fp;\n\t(void)l_outValue;\n");
			FString CallArgs = TEXT("Execution");
			int32 FrameOffset = 0;
			for (int32 i = 0; i < Entry.ParamCppTypes.Num(); ++i)
			{
				CallArgs += FString::Printf(TEXT(", *reinterpret_cast<const %s*>(l_fp + %d)"),
					*Entry.ParamCppTypes[i], FrameOffset);
				FrameOffset += Entry.ParamDWords[i];
			}
			if (Entry.ReturnCppType == TEXT("void"))
			{
				Impl += FString::Printf(TEXT("\t{RAW_SYMBOL}(%s);\n"), *CallArgs);
			}
			else
			{
				Impl += FString::Printf(TEXT("\t*reinterpret_cast<%s*>(l_outValue) = {RAW_SYMBOL}(%s);\n"),
					*Entry.ReturnCppType, *CallArgs);
			}
			Impl += TEXT("}\n");
		}

		if (FnView.bHasParmsEntry)
		{
			Impl += TEXT("{PARMS_ENTRY_COMMENT}\n");
			Impl += TEXT("void {PARMS_SYMBOL}(FScriptExecution& Execution, void* Object, void* Parms)\n{\n");
			Impl += TEXT("\t(void)Object;\n\t(void)Parms;\n");
			Impl += TEXT("\tSIZE_T ParmsOffset = 0;\n");
			FString CallArgs = TEXT("Execution");
			for (int32 i = 0; i < Entry.ParamCppTypes.Num(); ++i)
			{
				Impl += FString::Printf(TEXT("\tParmsOffset = Align(ParmsOffset, alignof(%s));\n"), *Entry.ParamCppTypes[i]);
				Impl += FString::Printf(TEXT("\tconst SIZE_T ParmOffset_%d = ParmsOffset;\n"), i);
				Impl += FString::Printf(TEXT("\tParmsOffset += sizeof(%s);\n"), *Entry.ParamCppTypes[i]);
				CallArgs += FString::Printf(TEXT(", *reinterpret_cast<const %s*>(reinterpret_cast<const uint8*>(Parms) + ParmOffset_%d)"),
					*Entry.ParamCppTypes[i], i);
			}
			if (Entry.ReturnCppType == TEXT("void"))
			{
				Impl += FString::Printf(TEXT("\t{RAW_SYMBOL}(%s);\n"), *CallArgs);
			}
			else
			{
				Impl += FString::Printf(TEXT("\tParmsOffset = Align(ParmsOffset, alignof(%s));\n"), *Entry.ReturnCppType);
				Impl += FString::Printf(TEXT("\t*reinterpret_cast<%s*>(reinterpret_cast<uint8*>(Parms) + ParmsOffset) = {RAW_SYMBOL}(%s);\n"),
					*Entry.ReturnCppType, *CallArgs);
			}
			Impl += TEXT("}\n");
		}

		FAngelscriptJITGenerationFunction GenFn;
		GenFn.ModuleKey = FnView.ModuleKey;
		GenFn.FunctionKey = FnView.FunctionKey;
		GenFn.ExecutionHash = FnView.ExecutionHash;
		GenFn.DebugHash = FnView.DebugHash;
		GenFn.EntryAbiHash = FnView.EntryAbiHash;
		GenFn.CanonicalDeclaration = FString(FnView.CanonicalDeclaration);
		const FString* FoundVirtualPath = VirtualPathByModuleHash.Find(FnView.ModuleKey.Hash.ToHexString());
		GenFn.SourceSection = FoundVirtualPath != nullptr ? *FoundVirtualPath : TEXT("/Angelscript/Game/Unknown.as");
		GenFn.SourceLine = 1;
		GenFn.SourceColumn = 1;
		GenFn.bHasVMEntry = FnView.bHasVMEntry;
		GenFn.bHasRawEntry = FnView.bHasRawEntry;
		GenFn.bHasParmsEntry = FnView.bHasParmsEntry;
		GenFn.VMEntrySymbol = Entry.SymbolBase + TEXT("_VMEntry");
		GenFn.RawEntrySymbol = Entry.SymbolBase;
		GenFn.ParmsEntrySymbol = Entry.SymbolBase + TEXT("_ParmsEntry");
		GenFn.RawEntryDeclaration = RawDecl;
		GenFn.ImplementationTemplate = MoveTemp(Impl);

		FnResult.Disposition = EAngelscriptStaticJITFunctionDisposition::Emitted;
		FnResult.EmittedFunction = MoveTemp(GenFn);
	}

	OutOutput.Disposition = EAngelscriptStaticJITTaskDisposition::Succeeded;
	return true;
}

bool RegisterAngelscriptTypedASTJITBackend(FString* OutError)
{
	FAngelscriptStaticJITBackendRegistry& Registry =
		GetAngelscriptStaticJITBackendRegistry();
	const IAngelscriptStaticJITBackendFactory* const Existing =
		Registry.FindFactory(FAngelscriptStaticJITBackendId::TypedAST());
	if (Existing == &AngelscriptTypedASTJIT_Private::GFactory)
	{
		return true;
	}
	if (Existing != nullptr)
	{
		if (OutError != nullptr)
		{
			*OutError = TEXT("StaticJIT backend registration rejected duplicate 'typed-ast' factory.");
		}
		return false;
	}
	const FAngelscriptStaticJITBackendRegistrationResult Result =
		Registry.RegisterFactory(AngelscriptTypedASTJIT_Private::GFactory);
	if (!Result.IsAccepted())
	{
		if (OutError != nullptr)
		{
			*OutError = TEXT("StaticJIT failed to register the built-in 'typed-ast' backend.");
		}
		return false;
	}
	return true;
}

bool FAngelscriptTypedASTJITGenerationCapabilityProfile::IsValid() const
{
	return !IdentityHash.IsZero();
}

FString FAngelscriptTypedASTJITGenerationCapabilityProfile::DumpNormalized() const
{
	return FString::Printf(TEXT("v%u:%u"), SchemaRevision, static_cast<uint32>(AvailableCapabilities));
}

bool FAngelscriptTypedASTJITExecutionRequirementsSnapshot::IsValid() const
{
	return !IdentityHash.IsZero();
}

FString FAngelscriptTypedASTJITExecutionRequirementsSnapshot::DumpNormalized() const
{
	return FString::Printf(TEXT("v%u:%u"), SchemaRevision, static_cast<uint32>(RequiredCapabilities));
}

bool BuildAngelscriptTypedASTJITGenerationCapabilityProfile(
	EAngelscriptTypedASTJITDirectCapability AvailableCapabilities,
	FAngelscriptTypedASTJITGenerationCapabilityProfile& OutProfile,
	FString* OutError)
{
	(void)OutError;
	OutProfile = {};
	OutProfile.AvailableCapabilities = AvailableCapabilities;
	OutProfile.IdentityHash = AngelscriptTypedASTJIT_Private::HashUtf8Domain(
		"AS.TypedASTJIT.CapabilityProfile.v1",
		OutProfile.DumpNormalized());
	return OutProfile.IsValid();
}

bool BuildAngelscriptTypedASTJITExecutionRequirementsSnapshot(
	const FAngelscriptTypedASTJITExecutionRequirementsInput& Input,
	FAngelscriptTypedASTJITExecutionRequirementsSnapshot& OutSnapshot,
	FString* OutError)
{
	EAngelscriptTypedASTJITDirectCapability Caps = EAngelscriptTypedASTJITDirectCapability::None;
	if (Input.bRequireFramePosition) Caps |= EAngelscriptTypedASTJITDirectCapability::FramePosition;
	if (Input.bBreakpointActive) Caps |= EAngelscriptTypedASTJITDirectCapability::LineCallback;
	if (Input.bStepActive) Caps |= EAngelscriptTypedASTJITDirectCapability::DebuggerStep;
	if (Input.bDebuggerLocalsRequired) Caps |= EAngelscriptTypedASTJITDirectCapability::DebuggerLocals;
	if (Input.bCoverageRecording) Caps |= EAngelscriptTypedASTJITDirectCapability::Coverage;
	if (Input.bLoopTimeoutRequired) Caps |= EAngelscriptTypedASTJITDirectCapability::LoopTimeout;
	if (Input.bAbortOrSuspendPollingRequired) Caps |= EAngelscriptTypedASTJITDirectCapability::AbortSuspend;
	if (Input.bRecursionBudgetRequired) Caps |= EAngelscriptTypedASTJITDirectCapability::RecursionBudget;
	return BuildAngelscriptTypedASTJITExecutionRequirementsSnapshot(Caps, OutSnapshot, OutError);
}

bool BuildAngelscriptTypedASTJITExecutionRequirementsSnapshot(
	EAngelscriptTypedASTJITDirectCapability RequiredCapabilities,
	FAngelscriptTypedASTJITExecutionRequirementsSnapshot& OutSnapshot,
	FString* OutError)
{
	(void)OutError;
	OutSnapshot = {};
	OutSnapshot.RequiredCapabilities = RequiredCapabilities;
	OutSnapshot.IdentityHash = AngelscriptTypedASTJIT_Private::HashUtf8Domain(
		"AS.TypedASTJIT.RequirementsSnapshot.v1",
		OutSnapshot.DumpNormalized());
	return OutSnapshot.IsValid();
}

FAngelscriptTypedASTJITExecutionRouteEligibility
EvaluateAngelscriptTypedASTJITExecutionRoute(
	const FAngelscriptTypedASTJITGenerationCapabilityProfile& Profile,
	const FAngelscriptTypedASTJITExecutionRequirementsSnapshot& Requirements,
	bool bDirectCalleeMismatch)
{
	FAngelscriptTypedASTJITExecutionRouteEligibility Result;
	if (!Profile.IsValid() || !Requirements.IsValid() || bDirectCalleeMismatch)
	{
		Result.Route = EAngelscriptTypedASTJITExecutionRoute::VM;
		Result.Reason = EAngelscriptTypedASTJITFallbackReason::BackendUnavailable;
		Result.StableDetail = TEXT("Invalid profile or callee mismatch.");
		return Result;
	}
	const EAngelscriptTypedASTJITDirectCapability Missing =
		Requirements.RequiredCapabilities & ~Profile.AvailableCapabilities;
	if (Missing != EAngelscriptTypedASTJITDirectCapability::None)
	{
		Result.Route = EAngelscriptTypedASTJITExecutionRoute::VM;
		Result.MissingCapabilities = Missing;
		Result.Reason = EAngelscriptTypedASTJITFallbackReason::BackendUnavailable;
		Result.StableDetail = LexToString(Missing);
		return Result;
	}
	Result.Route = EAngelscriptTypedASTJITExecutionRoute::TypedASTJIT;
	Result.Reason = EAngelscriptTypedASTJITFallbackReason::None;
	Result.StableDetail = TEXT("Eligible");
	return Result;
}

FAngelscriptHash256 BuildAngelscriptTypedASTJITProfiledContentIdentity(
	const FAngelscriptHash256& SourceExecutionHash,
	const FAngelscriptTypedASTJITGenerationCapabilityProfile& Profile)
{
	return AngelscriptTypedASTJIT_Private::HashUtf8Domain(
		"AS.TypedASTJIT.ProfiledContent.v1",
		SourceExecutionHash.ToHexString() + TEXT("|") + Profile.IdentityHash.ToHexString());
}

#endif // AS_CAN_GENERATE_JIT
