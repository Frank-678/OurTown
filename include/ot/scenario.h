#pragma once
#include "ot/game.h"
namespace ot { struct ScenarioSetup {Game game;optional<string> actionActor;}; ScenarioSetup parseScenarioCode(const string& code); ScenarioSetup loadScenarioFile(const filesystem::path& path); void printScenarioTemplate(); }
