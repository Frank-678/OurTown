#include "ot/scenario.h"
#include "ot/resolver.h"
namespace ot {
struct ScenarioPlayerSpec {
    string name,team,location,status="alive",lastOwnAction;
    double hp=4,initialHp=4;
    int stun=0,stunCap=3,violations=0,cultivation=0,knifeRun=-1;
    bool defaults=true,hpSpecified=false;
};

static pair<string,string> scenarioField(const string& token,int lineNumber){
    auto eq=token.find('=');
    if(eq==string::npos||eq==0||eq+1>=token.size())throw RuleError("OTMAP line "+to_string(lineNumber)+": expected key=value, got '"+token+"'.");
    return {lower(token.substr(0,eq)),token.substr(eq+1)};
}

static int scenarioNonnegativeInt(const string& text,const string& field,int lineNumber){
    try{size_t used=0;int value=stoi(text,&used);if(used!=text.size()||value<0)throw invalid_argument("range");return value;}
    catch(const exception&){throw RuleError("OTMAP line "+to_string(lineNumber)+": "+field+" must be a nonnegative integer.");}
}

static bool scenarioOnOff(string value,int lineNumber){
    value=lower(trim(value));
    if(value=="on"||value=="yes"||value=="true"||value=="auto")return true;
    if(value=="off"||value=="no"||value=="false"||value=="explicit")return false;
    throw RuleError("OTMAP line "+to_string(lineNumber)+": defaults must be on/off or auto/explicit.");
}

static AmmoType scenarioAmmo(string value,int lineNumber){
    value=lower(trim(value));
    if(value=="normal"||value=="n"||value=="std")return AmmoType::Normal;
    if(value=="ap")return AmmoType::AP;
    throw RuleError("OTMAP line "+to_string(lineNumber)+": gun chamber round must be normal or ap.");
}

static Item scenarioItem(string token,set<int>& usedIds,const set<int>& reservedIds,int& nextAuto,int lineNumber){
    token=lower(trim(token));if(token.empty())throw RuleError("OTMAP line "+to_string(lineNumber)+": empty item token.");
    Item item;string loadedText;
    auto lb=token.find('[');if(lb!=string::npos){auto rb=token.find(']',lb);if(rb!=token.size()-1)throw RuleError("OTMAP line "+to_string(lineNumber)+": malformed gun chamber list.");loadedText=token.substr(lb+1,rb-lb-1);token=token.substr(0,lb);}
    string mode;auto colon=token.find(':');if(colon!=string::npos){mode=token.substr(colon+1);token=token.substr(0,colon);}
    optional<int> explicitId;auto hash=token.find('#');if(hash!=string::npos){string idText=token.substr(hash+1);if(idText.empty())throw RuleError("OTMAP line "+to_string(lineNumber)+": missing item ID after #.");explicitId=scenarioNonnegativeInt(idText,"item ID",lineNumber);if(*explicitId==0)throw RuleError("OTMAP line "+to_string(lineNumber)+": item IDs start at 1.");token=token.substr(0,hash);}
    if(explicitId)item.id=*explicitId;else{while(usedIds.count(nextAuto)||reservedIds.count(nextAuto))nextAuto++;item.id=nextAuto++;}
    if(usedIds.count(item.id))throw RuleError("OTMAP line "+to_string(lineNumber)+": duplicate item ID #"+to_string(item.id)+".");
    usedIds.insert(item.id);
    if(token=="knife"){
        item.kind=ItemKind::Knife;if(mode.empty()||mode=="normal"||mode=="n")item.knifeMode=KnifeMode::Normal;else if(mode=="flying"||mode=="f")item.knifeMode=KnifeMode::Flying;else throw RuleError("OTMAP line "+to_string(lineNumber)+": knife mode must be normal or flying.");
        if(!loadedText.empty())throw RuleError("OTMAP line "+to_string(lineNumber)+": only guns have chambers.");
    }else if(token=="gun"){
        item.kind=ItemKind::Gun;if(!mode.empty())throw RuleError("OTMAP line "+to_string(lineNumber)+": gun does not take a colon mode.");
        if(!loadedText.empty()){stringstream rounds(loadedText);string round;while(getline(rounds,round,',')){item.loaded.push_back(scenarioAmmo(round,lineNumber));if(item.loaded.size()>2)throw RuleError("OTMAP line "+to_string(lineNumber)+": a gun holds at most two rounds.");}}
    }else if(token=="bullet"){
        item.kind=ItemKind::Bullet;if(mode.empty()||mode=="normal"||mode=="n")item.ammoType=AmmoType::Normal;else if(mode=="ap")item.ammoType=AmmoType::AP;else throw RuleError("OTMAP line "+to_string(lineNumber)+": bullet mode must be normal or ap.");
        if(!loadedText.empty())throw RuleError("OTMAP line "+to_string(lineNumber)+": bullet does not have chambers.");
    }else if(token=="wand"){
        item.kind=ItemKind::Wand;if(!mode.empty()||!loadedText.empty())throw RuleError("OTMAP line "+to_string(lineNumber)+": wand takes no mode/chamber.");
    }else throw RuleError("OTMAP line "+to_string(lineNumber)+": unknown item kind '"+token+"'.");
    return item;
}

static int scenarioResolveItem(const Player& player,string selector,int lineNumber){
    selector=lower(trim(selector));
    if(!selector.empty()&&selector[0]=='#'){
        int id=scenarioNonnegativeInt(selector.substr(1),"Aim item ID",lineNumber);
        for(const auto& item:player.inventory)if(item.id==id)return id;
        throw RuleError("OTMAP line "+to_string(lineNumber)+": player "+player.name+" does not carry #"+to_string(id)+".");
    }
    for(const auto& item:player.inventory){
        if(selector=="gun"&&item.kind==ItemKind::Gun)return item.id;
        if((selector=="knife/f"||selector=="flying-knife")&&item.kind==ItemKind::Knife&&item.knifeMode==KnifeMode::Flying)return item.id;
    }
    throw RuleError("OTMAP line "+to_string(lineNumber)+": Aim selector must resolve to #ID, gun, or knife/f.");
}

ScenarioSetup parseScenarioCode(const string& code){
    struct Directive {int line=0;vector<string> words;};
    vector<Directive> directives;map<string,ScenarioPlayerSpec> specs;vector<string> playerOrder;set<string> playerNamesLower;stringstream input(code);string line;int lineNumber=0;bool header=false;
    while(getline(input,line)){
        lineNumber++;line=trim(canonicalPunctuation(line));if(line.empty()||line[0]=='#')continue;
        auto words=split_ws(line);if(!header){if(words.size()!=1||lower(words[0])!="otmap/1")throw RuleError("OTMAP line "+to_string(lineNumber)+": first content line must be OTMAP/1.");header=true;continue;}
        if(lower(words[0])=="player"){
            if(words.size()<2)throw RuleError("OTMAP line "+to_string(lineNumber)+": player requires a name.");
            string name=words[1];string foldedName=lower(name);if(name.empty()||name[0]=='@'||name.find(':')!=string::npos)throw RuleError("OTMAP line "+to_string(lineNumber)+": invalid player name.");if(!playerNamesLower.insert(foldedName).second)throw RuleError("OTMAP line "+to_string(lineNumber)+": duplicate player name (case-insensitive) '"+name+"'.");ScenarioPlayerSpec s;s.name=name;s.team=name;s.location=name+".in";
            for(size_t i=2;i<words.size();++i){auto [key,value]=scenarioField(words[i],lineNumber);if(key=="team")s.team=value;else if(key=="hp"){
                    auto slash=value.find('/');try{s.hp=stod(value.substr(0,slash));s.initialHp=slash==string::npos?s.hp:stod(value.substr(slash+1));s.hpSpecified=true;}catch(const exception&){throw RuleError("OTMAP line "+to_string(lineNumber)+": hp must be CURRENT or CURRENT/INITIAL.");}
                }else if(key=="initial-hp"||key=="initial")s.initialHp=stod(value);else if(key=="loc"||key=="location")s.location=value;else if(key=="s"||key=="stun")s.stun=scenarioNonnegativeInt(value,key,lineNumber);else if(key=="m"||key=="stun-cap")s.stunCap=scenarioNonnegativeInt(value,key,lineNumber);else if(key=="v"||key=="violations")s.violations=scenarioNonnegativeInt(value,key,lineNumber);else if(key=="defaults")s.defaults=scenarioOnOff(value,lineNumber);else if(key=="cult"||key=="cultivation")s.cultivation=scenarioNonnegativeInt(value,key,lineNumber);else if(key=="status")s.status=lower(value);else if(key=="knife-run")s.knifeRun=scenarioNonnegativeInt(value,key,lineNumber);else if(key=="last")s.lastOwnAction=value;else throw RuleError("OTMAP line "+to_string(lineNumber)+": unknown player field '"+key+"'.");}
            if(s.name.empty()||s.team.empty()||s.initialHp<=0||s.hp<0)throw RuleError("OTMAP line "+to_string(lineNumber)+": invalid player name/team/HP.");
            specs[name]=s;playerOrder.push_back(name);
        }else directives.push_back({lineNumber,words});
    }
    if(!header)throw RuleError("Empty scenario: expected OTMAP/1.");
    if(specs.size()<2)throw RuleError("OTMAP requires at least two player declarations.");
    set<string> teams;vector<PlayerSeed> roster;for(const string& name:playerOrder){auto& s=specs[name];teams.insert(lower(s.team));roster.push_back({s.name,s.team,s.initialHp,{s.defaults},true});}if(teams.size()<2)throw RuleError("OTMAP requires at least two declared teams.");
    Game game(roster);game.phase=Phase::Standard;game.turn=1;game.compat={};game.dogWindow={};game.flyWindow={};game.pendingViolation={};game.pendingDqReview={};game.reportCase={};game.restoredActionRight.reset();game.nextItemId=1;for(auto& [_,items]:game.ground)items.clear();
    for(const string& name:playerOrder){auto& source=specs[name];Player& player=game.p(name);player.hp=source.hp;player.initialHp=source.initialHp;player.location=resolveLocationToken(game,source.location);player.stun=source.stun;player.stunCap=source.stunCap;player.violations=source.violations;player.cultivationCount=source.cultivation;player.lastOwnAction=source.lastOwnAction;
        player.knifeRun=source.knifeRun<0?(source.lastOwnAction=="get_knife"?1:0):min(2,source.knifeRun);
        if(player.knifeRun)player.lastOwnAction="get_knife";
        player.inventory.clear();player.aim.reset();player.alive=true;player.disqualified=false;player.absent=false;string status=source.status;
        if(status=="dead"){player.alive=false;player.hp=0;}
        else if(status=="dq"){player.alive=false;player.disqualified=true;}
        else if(status=="absent"||status=="absent/dq"){player.alive=false;player.disqualified=true;player.absent=true;}
        else if(status!="alive")throw RuleError("OTMAP player "+name+": status must be alive, dead, dq, or absent.");
        if(player.alive&&player.hp<=0)throw RuleError("OTMAP player "+name+": a living player must have HP>0.");
        if(player.violations>=3&&player.alive)throw RuleError("OTMAP player "+name+": V>=3 requires status=dq.");
    }

    set<int> reservedIds,usedIds;for(const auto& d:directives)if(!d.words.empty()&&(lower(d.words[0])=="inventory"||lower(d.words[0])=="ground"))for(size_t i=2;i<d.words.size();++i){string token=d.words[i];if(token=="=")continue;auto hash=token.find('#');if(hash!=string::npos){size_t end=hash+1;while(end<token.size()&&isdigit((unsigned char)token[end]))end++;if(end==hash+1)throw RuleError("OTMAP line "+to_string(d.line)+": missing item ID after #.");int id=stoi(token.substr(hash+1,end-hash-1));if(id<=0||!reservedIds.insert(id).second)throw RuleError("OTMAP line "+to_string(d.line)+": duplicate reserved item ID #"+to_string(id)+".");}}
    int nextAuto=1;optional<string> actionActor;optional<int> compatStep;string compatLast;
    for(const auto& d:directives){const auto& words=d.words;string command=lower(words[0]);
        if(command=="phase"){if(words.size()!=2)throw RuleError("OTMAP line "+to_string(d.line)+": phase standard|compatibility.");string value=lower(words[1]);if(value=="standard")game.phase=Phase::Standard;else if(value=="compatibility"||value=="compat")game.phase=Phase::Compatibility;else throw RuleError("OTMAP line "+to_string(d.line)+": unknown phase.");}
        else if(command=="dq-review"){if(words.size()!=2)throw RuleError("OTMAP line "+to_string(d.line)+": dq-review on|off.");game.administratorDqReviewEnabled=scenarioOnOff(words[1],d.line);}
        else if(command=="turn"){if(words.size()!=2)throw RuleError("OTMAP line "+to_string(d.line)+": turn requires one positive integer.");game.turn=scenarioNonnegativeInt(words[1],"turn",d.line);if(game.turn<1)throw RuleError("OTMAP line "+to_string(d.line)+": turn starts at 1.");}
        else if(command=="door"||command=="window"){
            if(words.size()!=3)throw RuleError("OTMAP line "+to_string(d.line)+": "+command+" requires house and state.");
            string house=resolveHouseToken(game,words[1]),state=lower(words[2]);if(command=="door"){if(state=="open")game.doors[house]=DoorState::Open;else if(state=="closed")game.doors[house]=DoorState::Closed;else if(state=="locked")game.doors[house]=DoorState::Locked;else if(state=="destroyed")game.doors[house]=DoorState::Destroyed;else throw RuleError("OTMAP line "+to_string(d.line)+": bad door state.");}else{if(state=="intact")game.windows[house]=WindowState::Intact;else if(state=="destroyed")game.windows[house]=WindowState::Destroyed;else throw RuleError("OTMAP line "+to_string(d.line)+": bad window state.");}}
        else if(command=="inventory"||command=="ground"){
            if(words.size()<2)throw RuleError("OTMAP line "+to_string(d.line)+": "+command+" requires an owner/location.");
            vector<Item>* destination=nullptr;if(command=="inventory")destination=&game.p(resolvePlayerToken(game,words[1])).inventory;else destination=&game.ground[resolveLocationToken(game,words[1])];for(size_t i=2;i<words.size();++i)if(words[i]!="=")destination->push_back(scenarioItem(words[i],usedIds,reservedIds,nextAuto,d.line));}
        else if(command=="aim"){
            if(words.size()<3)throw RuleError("OTMAP line "+to_string(d.line)+": aim PLAYER none | aim PLAYER WEAPON TARGET [via=door|window].");
            Player& player=game.p(resolvePlayerToken(game,words[1]));if(lower(words[2])=="none"){if(words.size()!=3)throw RuleError("OTMAP line "+to_string(d.line)+": aim PLAYER none takes no extra fields.");player.aim.reset();continue;}if(words.size()<4||words.size()>5)throw RuleError("OTMAP line "+to_string(d.line)+": aim PLAYER WEAPON TARGET [via=door|window].");string selector=words[2];int weaponId=scenarioResolveItem(player,selector,d.line);const Item& weapon=game.item(player,weaponId);if(weapon.kind!=ItemKind::Gun&&(weapon.kind!=ItemKind::Knife||weapon.knifeMode!=KnifeMode::Flying))throw RuleError("OTMAP line "+to_string(d.line)+": Aim weapon must be a gun or flying knife.");string target=resolveLocationToken(game,words[3]),route;if(words.size()==5){auto field=scenarioField(words[4],d.line);if(field.first!="via"||(lower(field.second)!="door"&&lower(field.second)!="window"))throw RuleError("OTMAP line "+to_string(d.line)+": via must be door or window.");route=lower(field.second);}if(!route.empty()&&(weapon.kind!=ItemKind::Gun||game.loc(target).kind!=LocKind::HouseInside))throw RuleError("OTMAP line "+to_string(d.line)+": via trajectory requires a gun aimed at a house interior.");player.aim=Aim{weapon.kind,weaponId,target,route};}
        else if(command=="action-right"||command=="actor"){if(words.size()!=2)throw RuleError("OTMAP line "+to_string(d.line)+": action-right PLAYER|none.");if(lower(words[1])=="none")actionActor.reset();else actionActor=resolvePlayerToken(game,words[1]);}
        else if(command=="compat"){if(words.size()<2||words.size()>3)throw RuleError("OTMAP line "+to_string(d.line)+": compat STEP [last=PLAYER].");compatStep=scenarioNonnegativeInt(words[1],"compat step",d.line);if(*compatStep>3)throw RuleError("OTMAP line "+to_string(d.line)+": compat step is 0..3.");if(words.size()==3){auto field=scenarioField(words[2],d.line);if(field.first!="last")throw RuleError("OTMAP line "+to_string(d.line)+": expected last=PLAYER.");compatLast=resolvePlayerToken(game,field.second);}}
        else if(command=="dog-window"){
            map<string,string> fields;for(size_t i=1;i<words.size();++i){auto field=scenarioField(words[i],d.line);fields[field.first]=field.second;}if(!fields.count("owner")||!fields.count("intruder")||!fields.count("house"))throw RuleError("OTMAP line "+to_string(d.line)+": dog-window owner=A intruder=B house=A.");game.dogWindow={true,resolvePlayerToken(game,fields["owner"]),resolvePlayerToken(game,fields["intruder"]),resolveHouseToken(game,fields["house"]),game.turn};}
        else if(command=="fly-window"){
            if(words.size()!=2)throw RuleError("OTMAP line "+to_string(d.line)+": fly-window owner=PLAYER.");
            auto field=scenarioField(words[1],d.line);if(field.first!="owner")throw RuleError("OTMAP line "+to_string(d.line)+": fly-window owner=PLAYER.");
            game.flyWindow={true,resolvePlayerToken(game,field.second),game.turn};}
        else throw RuleError("OTMAP line "+to_string(d.line)+": unknown directive '"+words[0]+"'.");
    }
    game.nextItemId=max(nextAuto,usedIds.empty()?1:*usedIds.rbegin()+1);if(compatStep){game.compat.step=*compatStep;game.compat.lastContributor=compatLast;}
    int present=0;for(const auto& [_,player]:game.players)if(player.alive)present++;if(game.phase==Phase::Compatibility&&present!=2)throw RuleError("OTMAP compatibility phase requires exactly two living players.");if(compatStep&&game.phase!=Phase::Compatibility)throw RuleError("OTMAP compat progress requires phase compatibility.");if(actionActor&&!game.p(*actionActor).alive)throw RuleError("OTMAP action-right holder must be alive.");
    if(game.dogWindow.active){const auto& dog=game.dogWindow;if(dog.owner!=dog.house||dog.owner==dog.intruder||!game.p(dog.owner).alive||!game.p(dog.intruder).alive||game.p(dog.owner).location!=Game::inside(dog.house)||game.p(dog.intruder).location!=Game::outside(dog.house)||game.doors.at(dog.house)!=DoorState::Open)throw RuleError("OTMAP dog-window must describe a living owner inside their own house, another living player outside (either team), and an open door.");game.dogWindow.openedAfterTurn=game.turn;}
    if(game.flyWindow.active){const auto& fly=game.flyWindow;if(!game.p(fly.owner).alive)throw RuleError("OTMAP fly-window owner must be alive.");}
    return {std::move(game),std::move(actionActor)};
}

ScenarioSetup loadScenarioFile(const filesystem::path& path){ifstream in(path);if(!in)throw RuleError("Cannot open OTMAP file: "+path.string());ostringstream code;code<<in.rdbuf();if(!in.good()&&!in.eof())throw RuleError("Failed while reading OTMAP file: "+path.string());return parseScenarioCode(code.str());}

void printScenarioTemplate(){cout<<R"MAP(OTMAP/1
# Omitted player state: team=<own name>, hp=4/4, own interior, S=0, M=3,
# V=0, defaults=on, cultivation=0, status=alive, no inventory, no Aim.
# Omitted world state: turn 1, Standard, closed doors, intact windows,
# empty ground (including no wand), no compatibility/dog/fly window/action right.
# Tower aliases: t1/tower.1 mean tower.1.in; tower.1.out is a distinct node.
player A team=red hp=3/5 loc=tower.3 s=1 m=3 v=0 defaults=on cult=2 status=alive
player B team=blue
player C team=blue hp=6 defaults=off
door A locked
window B destroyed
inventory A = gun#10[normal,ap] knife#11:flying bullet#12:ap
ground tower.3 = wand#20 bullet:normal
aim A #10 B.in via=door
turn 7
phase standard
dq-review on
action-right A
# Optional: compat 2 last=B
# Optional: dog-window owner=A intruder=B house=A
# Optional: fly-window owner=A
)MAP";}


} // namespace ot
