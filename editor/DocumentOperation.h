#pragma once

// Operacion del documento que puede fallar; la UI elige el titulo del error por esta clave.
enum class DocumentOperation { OpenWorld, CreateWorld, Save, AddMap, ReplaceScenario };
