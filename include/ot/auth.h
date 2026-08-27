#pragma once
#include "ot/common.h"

namespace ot {

struct UserSession {
    string username;
    filesystem::path historyRoot;
};

bool administratorPasswordConfigured();
bool secureSecretEquals(const string& supplied,const string& expected);
bool verifyAdministratorPasswordInteractive(istream& in,ostream& out,const string& purpose);
optional<UserSession> authenticateConfiguredUser(istream& in,ostream& out);

} // namespace ot
