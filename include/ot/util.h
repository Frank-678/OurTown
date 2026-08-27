#pragma once
#include "ot/model.h"
namespace ot {
string lower(string s); string trim(const string& s); void replaceAll(string& s,const string& from,const string& to);
string canonicalPunctuation(string s); string fieldSeparated(string s); vector<string> split_ws(const string& line); string join(const vector<string>& v,const string& sep);
string utcTimestampNow(); string newMatchId(); string jsonEscape(const string& s); string fingerprintText(const string& text);
string doorName(DoorState); string windowName(WindowState); string knifeName(KnifeMode); string ammoName(AmmoType); string intentName(Intent); string throwName(Throw);
} // namespace ot
