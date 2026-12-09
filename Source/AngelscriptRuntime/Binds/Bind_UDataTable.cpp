#include "Bind_UDataTable.h"

#include "Engine/DataTable.h"
#include "Containers/ScriptArray.h"

#include "AngelscriptBinds.h"
#include "Helper_PropertyBind.h"

/**
 * Data-table row mutation, wildcard row access, row handles, and category handles.
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | AngelScript usage signature                                                                          | Purpose / parameter notes                                                                                        |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | DataTable.EmptyTable();                                                                              | Removes every row while preserving the table schema.                                                             |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | TArray<FName> Names = DataTable.GetRowNames() const;                                                 | Returns all row names.                                                                                           |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | DataTable.RemoveRow(FName RowName);                                                                  | Removes a named row.                                                                                             |
 * |                                                                                                      | @param RowName Key of the row to remove.                                                                         |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | DataTable.AddRow(FName RowName, const ?& InRow);                                                   | Copies a wildcard struct value into a named row.                                                                 |
 * |                                                                                                      | @param RowName Key to add or replace.                                                                            |
 * |                                                                                                      | @param InRow Struct value whose exact type must match the table's RowStruct.                                     |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | bool bFound = DataTable.FindRow(FName RowName, ?& OutRow) const;                                  | Copies a named row into a wildcard output and reports success.                                                   |
 * |                                                                                                      | @param RowName Key to find.                                                                                      |
 * |                                                                                                      | @param OutRow Struct output whose exact type must match RowStruct.                                               |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | DataTable.GetAllRows(?& OutArray) const;                                                             | Copies every row into a caller-provided typed array.                                                             |
 * |                                                                                                      | @param OutArray TArray whose element type must exactly match RowStruct.                                          |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | bool bNull = RowHandle.IsNull() const;                                                               | Reports whether the row handle lacks a table or row name.                                                        |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | bool bEqual = LeftRowHandle == RightRowHandle;                                                       | Compares data-table and row-name identity.                                                                       |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | FString Text = RowHandle.ToDebugString(bool bUseFullPath = false) const;                             | Returns a diagnostic table/row description.                                                                      |
 * |                                                                                                      | @param bUseFullPath Includes the table's full object path when true.                                             |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | bool bFound = RowHandle.GetRow(?& OutRow) const;                                                  | Resolves the handle and copies its row into a wildcard output.                                                   |
 * |                                                                                                      | @param OutRow Struct output whose exact type must match the table schema.                                        |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | bool bNull = CategoryHandle.IsNull() const;                                                          | Reports whether the category handle lacks a table or column selection.                                           |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | bool bEqual = LeftCategoryHandle == RightCategoryHandle;                                             | Compares table, column, and category identity.                                                                   |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | TArray<FName> Names = CategoryHandle.GetRowNames() const;                                            | Returns row names selected by the category.                                                                      |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | bool bFound = CategoryHandle.GetRow(FName RowName, ?& OutRow) const;                              | Resolves a selected named row into a wildcard output.                                                            |
 * |                                                                                                      | @param RowName Selected row key.                                                                                 |
 * |                                                                                                      | @param OutRow Struct output whose exact type must match the table schema.                                        |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 * | CategoryHandle.GetRows(?& OutArray) const;                                                           | Copies every selected row into a typed array.                                                                    |
 * |                                                                                                      | @param OutArray TArray whose element type must exactly match the table schema.                                   |
 * +------------------------------------------------------------------------------------------------------+------------------------------------------------------------------------------------------------------------------+
 */

namespace
{
	void BindDataTableMethods(FAngelscriptBinds& Binds)
	{
		auto UDataTable_ = Binds.ExistingClassForTarget("UDataTable");

#if !WITH_UHT_ENGINE_BINDING
		UDataTable_.Method("void EmptyTable()", METHOD_TRIVIAL(UDataTable, EmptyTable));
#endif
		UDataTable_.Method("TArray<FName> GetRowNames() const", METHOD_TRIVIAL(UDataTable, GetRowNames));
#if !WITH_UHT_ENGINE_BINDING
		UDataTable_.Method("void RemoveRow(FName RowName)", METHODPR_TRIVIAL(void, UDataTable, RemoveRow, (FName)));
#endif
		UDataTable_.Method("void AddRow(FName RowName, const ?& InRow)", &FAngelscriptUDataTableBinds::AddRow);
		UDataTable_.Method("bool FindRow(FName RowName, ?& OutRow) const", &FAngelscriptUDataTableBinds::FindRow);
		UDataTable_.Method("void GetAllRows(?& OutArray) const", &FAngelscriptUDataTableBinds::GetAllRows);

		auto FDataTableRowHandle_ = Binds.ExistingClassForTarget("FDataTableRowHandle");

#if !WITH_UHT_ENGINE_BINDING
		FDataTableRowHandle_.Method("bool IsNull() const", METHOD_TRIVIAL(FDataTableRowHandle, IsNull));
#endif
		FDataTableRowHandle_.Method("bool opEquals(const FDataTableRowHandle& Other) const",
			METHODPR_TRIVIAL(bool, FDataTableRowHandle, operator==, (const FDataTableRowHandle&) const));
		FDataTableRowHandle_.Method("FString ToDebugString(bool bUseFullPath = false) const",
			METHODPR_TRIVIAL(FString, FDataTableRowHandle, ToDebugString, (bool) const));
		FDataTableRowHandle_.Method("bool GetRow(?& OutRow) const", &FAngelscriptUDataTableBinds::GetRowFromHandle);

		auto FDataTableCategoryHandle_ = Binds.ExistingClassForTarget("FDataTableCategoryHandle");

#if !WITH_UHT_ENGINE_BINDING
		FDataTableCategoryHandle_.Method("bool IsNull() const", METHOD_TRIVIAL(FDataTableCategoryHandle, IsNull));
#endif
		FDataTableCategoryHandle_.Method("bool opEquals(const FDataTableCategoryHandle& Other) const",
			METHODPR_TRIVIAL(bool, FDataTableCategoryHandle, operator==, (const FDataTableCategoryHandle&) const));
		FDataTableCategoryHandle_.Method("TArray<FName> GetRowNames() const", &FAngelscriptUDataTableBinds::GetCategoryRowNames);
		FDataTableCategoryHandle_.Method("bool GetRow(FName RowName, ?& OutRow) const", &FAngelscriptUDataTableBinds::GetCategoryRow);
		FDataTableCategoryHandle_.Method("void GetRows(?& OutArray) const", &FAngelscriptUDataTableBinds::GetCategoryRows);
	}

	void BindDataTableRowFields(FAngelscriptBinds& Binds)
	{
		for (const TObjectPtr<UScriptStruct>& Struct : Binds.GetTargetBindState().UStructTypeSnapshot)
		{
			if (!Struct->IsChildOf(FTableRowBase::StaticStruct())) continue;
			auto Row = Binds.ExistingClassForTarget(Struct->GetStructCPPName());
			for (TFieldIterator<FProperty> It(Struct.Get()); It; ++It)
			{
				FProperty* Property = *It;
				if (Property->ArrayDim != 1 || Property->HasAnyPropertyFlags(CPF_EditorOnly | CPF_Deprecated |
					CPF_NativeAccessSpecifierProtected | CPF_NativeAccessSpecifierPrivate)) continue;

				const auto* Numeric = CastField<FNumericProperty>(Property);
				FString Type;
				if (Numeric && !Numeric->IsEnum())
				{
					Type = Numeric->IsFloatingPoint()
						? (Property->IsA<FFloatProperty>() ? TEXT("float32") : TEXT("float64"))
						: Property->GetCPPType();
				}
				else if (Property->IsA<FNameProperty>()) Type = TEXT("FName");
				else if (Property->IsA<FStrProperty>()) Type = TEXT("FString");
				else continue;

#if WITH_EDITOR
				const auto Params = GetPropertyBindParams(Property);
				if (!Params.bCanRead || Params.bProtected) continue;
				const bool bWritable = Params.bCanWrite;
#else
				if (!Property->HasAnyPropertyFlags(CPF_BlueprintVisible)) continue;
				const bool bWritable = !Property->HasAnyPropertyFlags(CPF_BlueprintReadOnly);
#endif
				const FString Name = Property->GetName();
				const FString Declaration = FString::Printf(TEXT("%s%s %s"), bWritable ? TEXT("") : TEXT("const "), *Type, *Name);
				Row.Property(Declaration, Property->GetOffset_ForInternal());
			}
		}
	}
}

AS_FORCE_LINK const FAngelscriptBind Bind_UDataTable_Host(
	TEXT("UDataTable.HostMethods"),
	EAngelscriptBindPhase::PostReflectionBindings,
	[](FAngelscriptBinds& Binds)
	{
		if (!Binds.IsSharedDefinitions()) return;
		BindDataTableMethods(Binds);

		auto RowHandle = Binds.ExistingClassForTarget("FDataTableRowHandle");
		RowHandle.Property("UDataTable DataTable", &FDataTableRowHandle::DataTable);
		RowHandle.Property("FName RowName", &FDataTableRowHandle::RowName);

		auto CategoryHandle = Binds.ExistingClassForTarget("FDataTableCategoryHandle");
		CategoryHandle.Property("UDataTable DataTable", &FDataTableCategoryHandle::DataTable);
		CategoryHandle.Property("FName ColumnName", &FDataTableCategoryHandle::ColumnName);
		CategoryHandle.Property("FName RowContents", &FDataTableCategoryHandle::RowContents);

		BindDataTableRowFields(Binds);
	});

AS_FORCE_LINK const FAngelscriptBind Bind_UDataTable(
	TEXT("UDataTable"),
	EAngelscriptBindPhase::ExplicitBindings,
	[](FAngelscriptBinds& Binds)
	{
		if (!Binds.IsSharedDefinitions()) BindDataTableMethods(Binds);
	});

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_UDataTable() { return 1; } }
