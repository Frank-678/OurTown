#pragma once
#include "ot/game.h"
namespace ot { bool parseOnOff(string value,const string& field); vector<PlayerSeed> parseRoster(const string& spec,double defaultHp); void collectTerms(vector<PlayerSeed>& roster,bool administratorDqReviewEnabled=false); Game interactiveSetup(); }
