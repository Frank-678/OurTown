#include "ot/auth.h"
#include "ot/model.h"

namespace ot {
namespace {

optional<string> environmentValue(const char* key){
    const char* value=getenv(key);
    if(!value||!*value)return nullopt;
    return string(value);
}

bool validUsername(const string& username){
    if(username.empty()||username.size()>64)return false;
    return all_of(username.begin(),username.end(),[](unsigned char c){return isalnum(c)||c=='_'||c=='-'||c=='.';});
}

} // namespace

bool administratorPasswordConfigured(){return environmentValue("OUR_TOWN_ADMIN_PASSWORD").has_value();}

bool secureSecretEquals(const string& supplied,const string& expected){
    size_t width=max(supplied.size(),expected.size());
    size_t difference=supplied.size()^expected.size();
    for(size_t i=0;i<width;++i){
        unsigned char a=i<supplied.size()?static_cast<unsigned char>(supplied[i]):0;
        unsigned char b=i<expected.size()?static_cast<unsigned char>(expected[i]):0;
        difference|=static_cast<size_t>(a^b);
    }
    return difference==0;
}

bool verifyAdministratorPasswordInteractive(istream& in,ostream& out,const string& purpose){
    auto password=environmentValue("OUR_TOWN_ADMIN_PASSWORD");
    if(!password)throw RuleError("Administrator authentication is unavailable: set OUR_TOWN_ADMIN_PASSWORD before enabling administrator review.");
    out<<"Administrator password for "<<purpose<<" = ";
    string supplied;if(!getline(in,supplied))throw RuleError("Input ended during administrator authentication.");
    return secureSecretEquals(supplied,*password);
}

optional<UserSession> authenticateConfiguredUser(istream& in,ostream& out){
    auto configuredName=environmentValue("OUR_TOWN_USER_NAME");
    auto configuredPassword=environmentValue("OUR_TOWN_USER_PASSWORD");
    if(!configuredName&&!configuredPassword)return nullopt;
    if(!configuredName||!configuredPassword)throw RuleError("User authentication requires both OUR_TOWN_USER_NAME and OUR_TOWN_USER_PASSWORD.");
    if(!validUsername(*configuredName))throw RuleError("OUR_TOWN_USER_NAME may contain only letters, digits, '.', '_', and '-'.");
    out<<"User name = ";string suppliedName;if(!getline(in,suppliedName))throw RuleError("Input ended during user authentication.");
    out<<"User password = ";string suppliedPassword;if(!getline(in,suppliedPassword))throw RuleError("Input ended during user authentication.");
    if(suppliedName!=*configuredName||!secureSecretEquals(suppliedPassword,*configuredPassword))throw RuleError("User authentication failed.");
    auto root=environmentValue("OUR_TOWN_HISTORY_DIR");
    return UserSession{*configuredName,root?filesystem::path(*root):filesystem::path("our_town_history")};
}

} // namespace ot
