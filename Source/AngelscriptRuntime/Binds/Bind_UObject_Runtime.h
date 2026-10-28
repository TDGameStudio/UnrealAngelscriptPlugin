#pragma once
#include "AngelscriptInclude.h"
#include "as_definitions.h"
struct FAngelscriptTypeDatabase;
class FAngelscriptBindDatabase;
class asCDefinitions;
void PrepareRuntimeUObjectTypeAdapters(FAngelscriptTypeDatabase& Database,
	const FAngelscriptBindDatabase& BindDatabase, const asCDefinitions& Definitions);
