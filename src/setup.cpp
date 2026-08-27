#include "ot/setup.h"
#include "ot/auth.h"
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

void collectTerms(vector<PlayerSeed>& roster,bool administratorDqReviewEnabled) {
    cout<<"\nFinal pre-match term (required)\n"
          <<"Civilized play: I will use the declared language in good faith, keep the game civil, and accept public rule adjudication.\n";
    for(auto& seed:roster){
        while(true){
            cout<<seed.name<<", type AGREE to accept = ";
            string answer;if(!getline(cin,answer))throw RuleError("Input ended during the required agreement step.");
            string a=lower(trim(answer));seed.termsAccepted=(a=="agree"||a=="yes"||a=="y");seed.termsAdminOverride=false;
            if(seed.termsAccepted)break;
            if(!administratorDqReviewEnabled){
                cout<<seed.name<<" is marked ABSENT/DQ before turn 1.\n";
                break;
            }
            cout<<"ADMINISTRATOR DQ REVIEW: "<<seed.name<<" did not accept the pre-match term. "
                  <<"[confirm = ABSENT/DQ; keep = allow this response and continue; retry = discard it and ask again] = ";
            string decision;if(!getline(cin,decision))throw RuleError("Input ended during administrator DQ review.");
            decision=lower(trim(decision));
            if(decision!="confirm"&&decision!="dq"&&decision!="keep"&&decision!="continue"&&decision!="retry"&&decision!="reenter"&&decision!="re-enter"){
                cout<<"ERROR: administrator choice must be confirm, keep, or retry.\n";
                continue;
            }
            if(!verifyAdministratorPasswordInteractive(cin,cout,"pre-match DQ decision")){
                cout<<"ERROR: administrator authentication failed; the term response remains pending.\n";
                continue;
            }
            if(decision=="confirm"||decision=="dq"){
                cout<<"Administrator confirmed pre-match ABSENT/DQ for "<<seed.name<<".\n";
                break;
            }
            if(decision=="keep"||decision=="continue"){
                seed.termsAdminOverride=true;
                cout<<"Administrator waived pre-match DQ for "<<seed.name<<"; the non-acceptance response remains recorded.\n";
                break;
            }
            if(decision=="retry"||decision=="reenter"||decision=="re-enter"){
                cout<<"Administrator invalidated the non-acceptance response; re-enter the term response for "<<seed.name<<".\n";
                continue;
            }
        }
    }
}

Game interactiveSetup() {
    int n,k;double defaultHp;cout<<"Number of players N = ";cin>>n;cout<<"Number of teams K = ";cin>>k;cout<<"Default HP (used when a player's HP is blank) = ";cin>>defaultHp;string dummy;getline(cin,dummy);if(n<2||k<2||k>n||defaultHp<=0)throw RuleError("Require N>=2, 2<=K<=N, default HP>0.");cout<<"Enable administrator DQ review (on/off) = ";string reviewText;getline(cin,reviewText);bool administratorDqReviewEnabled=parseOnOff(reviewText,"Administrator DQ review");vector<string> teams(k);for(int i=0;i<k;++i){cout<<"Team "<<i+1<<" name = ";getline(cin,teams[i]);if(trim(teams[i]).empty())throw RuleError("Team name cannot be empty.");}
    vector<PlayerSeed> r;set<string> used;for(int i=0;i<n;++i){string name,team,hpText,defaultsText;cout<<"Player "<<i+1<<" name = ";getline(cin,name);if(name.empty()||used.count(lower(name)))throw RuleError("Player name must be unique and non-empty.");used.insert(lower(name));cout<<"Team for "<<name<<" (name or 1.."<<k<<") = ";getline(cin,team);if(!team.empty()&&all_of(team.begin(),team.end(),::isdigit)){int x=stoi(team);if(x<1||x>k)throw RuleError("Bad team index.");team=teams[x-1];}else if(find(teams.begin(),teams.end(),team)==teams.end())throw RuleError("Unknown team.");cout<<"Initial HP for "<<name<<" ["<<defaultHp<<"] = ";getline(cin,hpText);double hp=trim(hpText).empty()?defaultHp:stod(hpText);if(hp<=0)throw RuleError("Personal HP must be positive.");cout<<"Parameter defaults for "<<name<<" (on/off) = ";getline(cin,defaultsText);bool parameterDefaults=parseOnOff(defaultsText,"Parameter defaults for "+name);r.push_back({name,team,hp,{parameterDefaults},true});}
    collectTerms(r,administratorDqReviewEnabled);
    Game game(r);game.administratorDqReviewEnabled=administratorDqReviewEnabled;return game;
}


} // namespace ot
