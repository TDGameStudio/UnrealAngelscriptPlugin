#pragma once
#include "Core/AngelscriptInclude.h"

// Test transport for the current detached Builder -> registration pipeline.
// This is not an implementation of the retired module CompileFunction API.
int CompileHeaderShimSource(asIScriptEngine& Engine,const char* ModuleName,
    const char* SectionName,const char* Source,asIScriptModule*& Module,asIScriptFunction*& Function);
