#include "ot/setup.h"
namespace ot {
bool parseOnOff(string value,const string& field) {
    value=lower(trim(value));
    if(value=="on"||value=="yes"||value=="y"||value=="true"||value=="auto"||value=="defaults")return true;
    if(value=="off"||value=="no"||value=="n"||value=="false"||value=="explicit"||value=="strict")return false;
    throw RuleError(field+" must be on/off (aliases: auto/explicit, yes/no).");
}

vector<PlayerSeed> parseRoster(const string& spec,double defaultHp) {
    vector<PlayerSeed> r;
    set<string> namesLower, teamsLower;
    stringstream ss(spec); string part;
    while(getline(ss,part,',')) {
        vector<string> fields;stringstream ps(part);string field;while(getline(ps,field,':'))fields.push_back(trim(field));
        if(fields.size()<2||fields.size()>4) throw RuleError("--players format: A:red[:HP[:auto|explicit]],B:blue[:HP[:auto|explicit]]");
        string name=fields[0],team=fields[1];double hp=defaultHp;
        if(fields.size()==3){try{hp=stod(fields[2]);}catch(const exception&){throw RuleError("Invalid HP for player "+name+".");}}
        if(fields.size()==4){try{hp=stod(fields[2]);}catch(const exception&){throw RuleError("A personal HP is required before the per-player defaults option for "+name+".");}}
        bool parameterDefaults=fields.size()<4?true:parseOnOff(fields[3],"Parameter defaults for "+name);
        string nl=lower(name), tl=lower(team);
        if(name.empty()||team.empty()||hp<=0) throw RuleError("Player/team must be non-empty and personal HP must be positive.");
        if(name.find(':')!=string::npos||name.front()=='@') throw RuleError("Player names cannot contain ':' or begin with '@'.");
        if(namesLower.count(nl)) throw RuleError("Player names must be unique (case-insensitive).");
        namesLower.insert(nl); teamsLower.insert(tl); r.push_back({name,team,hp,{parameterDefaults},true});
    }
    if(r.size()<2) throw RuleError("At least two players are required.");
    if(teamsLower.size()<2) throw RuleError("At least two teams are required.");
    return r;
}

void collectTerms(vector<PlayerSeed>& roster) {
    cout<<"\nFinal pre-match term (required)\n"
          <<"Civilized play: I will use the declared language in good faith, keep the game civil, and accept public rule adjudication.\n";
    for(auto& seed:roster){
        cout<<seed.name<<", type AGREE to accept; any other response means ABSENT/DQ = ";
        string answer;if(!getline(cin,answer))throw RuleError("Input ended during the required agreement step.");
        string a=lower(trim(answer));seed.termsAccepted=(a=="agree"||a=="yes"||a=="y");
        if(!seed.termsAccepted)cout<<seed.name<<" is marked ABSENT/DQ before turn 1.\n";
    }
}

Game interactiveSetup() {
    int n,k;double defaultHp;cout<<"Number of players N = ";cin>>n;cout<<"Number of teams K = ";cin>>k;cout<<"Default HP (used when a player's HP is blank) = ";cin>>defaultHp;string dummy;getline(cin,dummy);if(n<2||k<2||k>n||defaultHp<=0)throw RuleError("Require N>=2, 2<=K<=N, default HP>0.");vector<string> teams(k);for(int i=0;i<k;++i){cout<<"Team "<<i+1<<" name = ";getline(cin,teams[i]);if(trim(teams[i]).empty())throw RuleError("Team name cannot be empty.");}
    vector<PlayerSeed> r;set<string> used;for(int i=0;i<n;++i){string name,team,hpText,defaultsText;cout<<"Player "<<i+1<<" name = ";getline(cin,name);if(name.empty()||used.count(lower(name)))throw RuleError("Player name must be unique and non-empty.");used.insert(lower(name));cout<<"Team for "<<name<<" (name or 1.."<<k<<") = ";getline(cin,team);if(!team.empty()&&all_of(team.begin(),team.end(),::isdigit)){int x=stoi(team);if(x<1||x>k)throw RuleError("Bad team index.");team=teams[x-1];}else if(find(teams.begin(),teams.end(),team)==teams.end())throw RuleError("Unknown team.");cout<<"Initial HP for "<<name<<" ["<<defaultHp<<"] = ";getline(cin,hpText);double hp=trim(hpText).empty()?defaultHp:stod(hpText);if(hp<=0)throw RuleError("Personal HP must be positive.");cout<<"Parameter defaults for "<<name<<" (on/off) = ";getline(cin,defaultsText);bool parameterDefaults=parseOnOff(defaultsText,"Parameter defaults for "+name);r.push_back({name,team,hp,{parameterDefaults},true});}
    collectTerms(r);
    return Game(r);
}


} // namespace ot
