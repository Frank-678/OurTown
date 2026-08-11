#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <iomanip>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <tuple>
#include <unordered_map>
#include <utility>
#include <vector>

using namespace std;

namespace ot {

struct RuleError : runtime_error { using runtime_error::runtime_error; };

enum class DoorState { Open, Closed, Locked, Destroyed };
enum class WindowState { Intact, Destroyed };
enum class KnifeMode { Normal, Flying };
enum class AmmoType { Normal, AP };
enum class ItemKind { Knife, Gun, Bullet, Wand };
enum class LocKind { HouseInside, HouseRoof, HouseOutside, Tower, Open };
enum class Intent { Accidental, Deliberate };
enum class Phase { Compatibility, Standard };
enum class Throw { Rock, Paper, Scissors };

struct LanguageOptions {
    bool parameterDefaults=true;
};

struct PlayerSeed {
    string name;
    string team;
    double hp=4;
    LanguageOptions language;
    bool termsAccepted=true;
};

static string lower(string s) {
    transform(s.begin(), s.end(), s.begin(), [](unsigned char c){ return (char)tolower(c); });
    return s;
}

static string trim(const string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b-a+1);
}

static void replaceAll(string& s,const string& from,const string& to) {
    if(from.empty())return;
    size_t pos=0;
    while((pos=s.find(from,pos))!=string::npos){s.replace(pos,from.size(),to);pos+=to.size();}
}

static string canonicalPunctuation(string s) {
    for(const auto& [from,to]:vector<pair<string,string>>{
        {"！","!"},{"？","?"},{"～","~"},{"｜","|"},{"，",","},
        {"：",":"},{"（","("},{"）",")"},{"＃","#"},{"＋","+"},
        {"－","-"},{"＞",">"},{"＜","<"},{"＠","@"},{"．","."},{"／","/"}
    }) replaceAll(s,from,to);
    return s;
}

static string fieldSeparated(string s) {
    for(char& c:s) if(c=='|'||c==',') c=' ';
    return s;
}

static vector<string> split_ws(const string& line) {
    vector<string> out;
    string cur;
    bool quote = false;
    char qc = 0;
    for (size_t i=0;i<line.size();++i) {
        char c=line[i];
        if (quote) {
            if (c==qc) quote=false;
            else cur += c;
        } else if (c=='\'' || c=='"') {
            quote=true; qc=c;
        } else if (isspace((unsigned char)c)) {
            if (!cur.empty()) { out.push_back(cur); cur.clear(); }
        } else cur += c;
    }
    if (quote) throw RuleError("Unclosed quote.");
    if (!cur.empty()) out.push_back(cur);
    return out;
}

static string join(const vector<string>& v, const string& sep) {
    string s;
    for (size_t i=0;i<v.size();++i) { if (i) s += sep; s += v[i]; }
    return s;
}

static string doorName(DoorState s) {
    switch(s){case DoorState::Open:return "open";case DoorState::Closed:return "closed";case DoorState::Locked:return "locked";case DoorState::Destroyed:return "destroyed";}
    return "?";
}
static string windowName(WindowState s){return s==WindowState::Intact?"intact":"destroyed";}
static string knifeName(KnifeMode s){return s==KnifeMode::Normal?"normal":"flying";}
static string ammoName(AmmoType s){return s==AmmoType::Normal?"normal":"ap";}
static string intentName(Intent s){return s==Intent::Accidental?"accidental":"deliberate";}
static string throwName(Throw t){return t==Throw::Rock?"rock":t==Throw::Paper?"paper":"scissors";}

struct Location {
    string key;
    LocKind kind{};
    int z=1;
    string house;
    int towerFloor=0;
    string projection;
    bool remoteAllowed() const { return kind != LocKind::HouseInside; }
};

struct Item {
    int id=0;
    ItemKind kind=ItemKind::Knife;
    KnifeMode knifeMode=KnifeMode::Normal;
    AmmoType ammoType=AmmoType::Normal;
    vector<AmmoType> loaded;

    string label() const {
        ostringstream o;
        if (kind==ItemKind::Knife) o << "knife#" << id << ":" << knifeName(knifeMode);
        else if (kind==ItemKind::Gun) {
            o << "gun#" << id << "[";
            for(size_t i=0;i<loaded.size();++i){if(i)o<<",";o<<ammoName(loaded[i]);}
            o << "]";
        } else if (kind==ItemKind::Bullet) o << "bullet#" << id << ":" << ammoName(ammoType);
        else o << "wand#" << id;
        return o.str();
    }
};

struct Aim {
    ItemKind weaponKind=ItemKind::Gun;
    int weaponId=0;
    string target;
    string penetrate; // "", "door", "window"
};

struct Player {
    string name;
    string team;
    double hp=4;
    double initialHp=4;
    string location;
    int stun=0;
    int stunCap=3;
    int violations=0;
    vector<Item> inventory;
    optional<Aim> aim;
    int cultivationCount=0;
    bool alive=true;
    bool disqualified=false;
    bool absent=false;
    bool termsAccepted=true;
    LanguageOptions language;
    string lastOwnAction;

    bool raw() const { return inventory.empty(); }
};

struct DogWindow {
    bool active=false;
    string owner;
    string intruder;
    string house;
    int openedAfterTurn=0;
};

struct PendingViolation {
    bool active=false;
    string accused;
    Intent intent=Intent::Deliberate;
    string type; // currently: self_teleport
    string beforeLocation;
    string afterLocation;
    bool canPreserveIfAccusedWins=false;
    int turn=0;
};

struct ReportCase {
    bool active=false;
    string reporter;
    string accused;
    Intent intent=Intent::Deliberate;
    PendingViolation violation;
    int rounds=0;
    int reporterWins=0;
    int accusedWins=0;
    bool deathMode=false;
};

struct CallbackResult {
    string accused;
    Intent intent=Intent::Accidental;
    bool restoreOriginalActionRight=false;
};

struct CompatState {
    int step=0; // 0 small-knife, 1 rush-home, 2 pants, 3 finish
    string lastContributor;
};

struct ActionCommand {
    string verb;
    vector<string> args;
    string canonical() const {
        string out=verb;
        for(const auto& arg:args) out += " " + arg;
        return out;
    }
};

class Game {
public:
    map<string,Location> locations;
    map<string,DoorState> doors;
    map<string,WindowState> windows;
    map<string,Player> players;
    map<string,vector<Item>> ground;
    vector<string> log;
    int nextItemId=1;
    int turn=1;
    Phase phase=Phase::Standard;
    CompatState compat;
    DogWindow dogWindow;
    PendingViolation pendingViolation;
    ReportCase reportCase;
    optional<string> restoredActionRight;

    Game() = default;
    static vector<PlayerSeed> uniformRoster(const vector<pair<string,string>>& roster,double hp){vector<PlayerSeed> out;for(const auto& [name,team]:roster)out.push_back({name,team,hp,{},true});return out;}
    static vector<PlayerSeed> seededRoster(const vector<tuple<string,string,double>>& roster){vector<PlayerSeed> out;for(const auto& [name,team,hp]:roster)out.push_back({name,team,hp,{},true});return out;}
    Game(const vector<PlayerSeed>& roster) {
        for (const auto& seed:roster) addHouse(seed.name);
        addTower();
        for (string k: {"arena","church"}) {
            locations[k] = Location{k,LocKind::Open,1,"",0,k};
            ground[k] = {};
        }
        for (const auto& seed:roster) {
            if(seed.hp<=0)throw RuleError("Every player's initial HP must be positive.");
            Player p; p.name=seed.name; p.team=seed.team; p.hp=seed.hp; p.initialHp=seed.hp; p.location=inside(seed.name);
            p.language=seed.language;p.termsAccepted=seed.termsAccepted;
            if(!seed.termsAccepted){p.alive=false;p.disqualified=true;p.absent=true;}
            players[seed.name]=p;
        }
        ground[tower(3)].push_back(makeItem(ItemKind::Wand));
        int present=0;for(const auto& [_,q]:players)if(q.alive)present++;
        if (roster.size()==2&&present==2) phase=Phase::Compatibility;
    }
    Game(const vector<tuple<string,string,double>>& roster):Game(seededRoster(roster)){}
    Game(const vector<pair<string,string>>& roster,double hp=4):Game(uniformRoster(roster,hp)){}

    static string inside(const string& h){return h+":inside";}
    static string roof(const string& h){return h+":roof";}
    static string outside(const string& h){return h+":outside";}
    static string tower(int f){return "tower:"+to_string(f);}

    Item makeItem(ItemKind k) {
        Item x; x.id=nextItemId++; x.kind=k;
        if (k==ItemKind::Knife) x.knifeMode=KnifeMode::Normal;
        if (k==ItemKind::Bullet) x.ammoType=AmmoType::Normal;
        return x;
    }

    Player& p(const string& n) {
        auto it=players.find(n); if(it==players.end()) throw RuleError("Unknown player: "+n); return it->second;
    }
    const Player& p(const string& n) const {
        auto it=players.find(n); if(it==players.end()) throw RuleError("Unknown player: "+n); return it->second;
    }
    const Location& loc(const string& k) const {
        auto it=locations.find(k); if(it==locations.end()) throw RuleError("Unknown location: "+k); return it->second;
    }

    vector<string> playerNames() const { vector<string> v; for(auto& kv:players)v.push_back(kv.first); return v; }

    void addHouse(const string& h) {
        string proj="house:"+h;
        locations[inside(h)] = Location{inside(h),LocKind::HouseInside,1,h,0,proj};
        locations[roof(h)] = Location{roof(h),LocKind::HouseRoof,2,h,0,proj};
        locations[outside(h)] = Location{outside(h),LocKind::HouseOutside,1,h,0,"outside:"+h};
        doors[h]=DoorState::Closed; windows[h]=WindowState::Intact;
        ground[inside(h)]={}; ground[roof(h)]={}; ground[outside(h)]={};
    }
    void addTower(){for(int f=1;f<=3;++f){string k=tower(f);locations[k]=Location{k,LocKind::Tower,f,"",f,"tower"};ground[k]={};}}

    void requireAlive(Player& q) {
        if (!q.alive) throw RuleError(q.name + (q.absent?" is absent/disqualified.":q.disqualified?" is disqualified.":" is dead."));
    }
    void requireAwake(Player& q) { if(q.stun>0) throw RuleError(q.name+" has S="+to_string(q.stun)+"; this action right can only be used to wake."); }

    void breakAimUnlessCompatible(Player& q, const string& action) {
        if (!q.aim) return;
        if (action=="aim" || action=="load" || action=="fire") return;
        q.aim.reset();
        log.push_back(q.name+"'s Aim was cancelled by incompatible action ["+action+"].");
    }
    Player& beginAction(const string& name, const string& action, bool allowStunned=false) {
        Player& q=p(name); requireAlive(q); if(!allowStunned) requireAwake(q); breakAimUnlessCompatible(q,action); return q;
    }
    void finishAction(Player& q, const string& action) { q.lastOwnAction=action; checkDeath(q); }

    void checkDeath(Player& q) {
        if(q.alive && q.hp<=0) {
            q.alive=false; q.aim.reset();
            auto& pile=ground[q.location]; pile.insert(pile.end(),q.inventory.begin(),q.inventory.end());
            vector<string> labels; for(auto& x:q.inventory) labels.push_back(x.label()); q.inventory.clear();
            log.push_back(q.name+" died naturally at "+q.location+"; dropped ["+join(labels,", ")+"].");
        }
    }

    void disqualifyIfThird(Player& q) {
        if(q.violations>=3 && q.alive) {
            q.alive=false; q.disqualified=true; q.aim.reset();
            log.push_back(q.name+" reached V=3 and is immediately disqualified. Inventory remains attached to the disqualified public player record and is not dropped.");
        }
    }

    void addViolation(Player& q) {
        q.violations++;
        log.push_back(q.name+" confirmed violation count -> V="+to_string(q.violations)+".");
        disqualifyIfThird(q);
    }

    Item& item(Player& q, int id) {
        for(auto& x:q.inventory) if(x.id==id) return x;
        throw RuleError(q.name+" does not carry item #"+to_string(id)+".");
    }
    const Item& item(const Player& q, int id) const {
        for(auto& x:q.inventory) if(x.id==id) return x;
        throw RuleError(q.name+" does not carry item #"+to_string(id)+".");
    }
    void eraseItem(Player& q, int id) {
        auto it=find_if(q.inventory.begin(),q.inventory.end(),[&](auto& x){return x.id==id;});
        if(it==q.inventory.end()) throw RuleError("Item not found.");
        q.inventory.erase(it);
    }

    vector<string> damagePositions(const string& attacker,const vector<string>& targets,double damage=1) {
        set<string> targetSet(targets.begin(),targets.end());
        vector<string> victims;
        for(auto& [n,q]:players) if(q.alive && targetSet.count(q.location) && n!=attacker) {
            q.hp -= damage; victims.push_back(n);
            ostringstream o; o<<n<<" took "<<damage<<" position damage -> HP="<<q.hp<<"."; log.push_back(o.str());
            checkDeath(q);
        }
        return victims;
    }
    vector<string> damagePosition(const string& attacker,const string& target,double damage=1){return damagePositions(attacker,{target},damage);}
    bool hasDamageablePlayersAt(const string& attacker,const string& target) const {for(const auto& [n,q]:players)if(q.alive&&n!=attacker&&q.location==target)return true;return false;}

    void applyStun(Player& q, int d) {
        if(q.stunCap==0){log.push_back(q.name+" has M=0 and is immune to new stun.");return;}
        int oldM=q.stunCap, T=q.stun+d;
        if(T<oldM) q.stun=T;
        else { q.stun=oldM; q.stunCap=max(0,oldM-1); }
        log.push_back(q.name+" receives +"+to_string(d)+" stun -> S="+to_string(q.stun)+", M="+to_string(q.stunCap)+".");
    }

    bool groundAccessible(const Location& a,const Location& b) const {
        if(a.z!=1||b.z!=1) return false;
        if(a.kind==LocKind::HouseInside){auto s=doors.at(a.house);if(s!=DoorState::Open&&s!=DoorState::Destroyed)return false;}
        if(b.kind==LocKind::HouseInside){auto s=doors.at(b.house);if(s!=DoorState::Open&&s!=DoorState::Destroyed)return false;}
        return true;
    }
    bool canMove(const string& a,const string& b) const {
        if(a==b) return false;
        const auto& s=loc(a);
        const auto& d=loc(b);
        if(groundAccessible(s,d))return true;
        if(s.kind==LocKind::Tower&&d.kind==LocKind::Tower)return abs(s.towerFloor-d.towerFloor)==1;
        if(s.kind==LocKind::Tower&&s.towerFloor==3&&d.kind==LocKind::HouseRoof)return true;
        if(((s.kind==LocKind::HouseInside&&d.kind==LocKind::HouseRoof)||
            (s.kind==LocKind::HouseRoof&&d.kind==LocKind::HouseInside))&&
           s.house==d.house)return true;
        if(s.kind==LocKind::HouseRoof&&d.kind==LocKind::HouseOutside&&s.house==d.house)return true;
        return false;
    }

    void requireNearDoor(const Player& q,const string& h) const {
        if(!doors.count(h)) throw RuleError("Unknown house: "+h);
        if(q.location!=inside(h)&&q.location!=outside(h)) throw RuleError(q.name+" is not at the inside/outside side of "+h+".door.");
    }

    void openDoor(const string& name,const string& h) {
        Player& q=beginAction(name,"open"); requireNearDoor(q,h);
        auto& d=doors[h]; if(d==DoorState::Destroyed)throw RuleError("The door no longer exists."); if(d==DoorState::Open)throw RuleError("The door is already open.");
        bool locked=(d==DoorState::Locked);
        if(locked && q.location!=inside(h)) throw RuleError("A locked door cannot be opened from outside.");
        d=DoorState::Open;
        log.push_back(name+(locked?" unlocks and opens ":" opens ")+h+".door.");
        // Dog trigger: owner inside own house, enemy outside, enemy opens.
        if(name!=h && players.count(h) && players[h].alive && players[h].location==inside(h) && q.location==outside(h) && players[h].team!=q.team) {
            dogWindow={true,h,name,h,turn};
            log.push_back("Close-the-Door-and-Beat-the-Dog window armed for "+h+" against "+name+" on the immediately following ordinary contest.");
        }
        finishAction(q,"open");
    }
    void closeDoor(const string& name,const string& h){Player& q=beginAction(name,"close");requireNearDoor(q,h);if(doors[h]!=DoorState::Open)throw RuleError("Only an open door can be closed.");doors[h]=DoorState::Closed;log.push_back(name+" closes "+h+".door.");finishAction(q,"close");}
    void lockDoor(const string& name,const string& h){Player& q=beginAction(name,"lock");requireNearDoor(q,h);if(doors[h]!=DoorState::Closed)throw RuleError("Only a closed door can be locked.");doors[h]=DoorState::Locked;log.push_back(name+" locks "+h+".door.");finishAction(q,"lock");}

    void moveImpl(const string& name,const string& dst,optional<Intent> violationIntent){
        Player& q=beginAction(name,"move");
        string src=q.location;
        if(violationIntent==Intent::Deliberate){
            if(src==dst)throw RuleError("A marked illegal move must change position.");
            if(canMove(src,dst))throw RuleError("Marked illegal move rejected: "+src+" -> "+dst+" is an ordinary legal move. Use -> without cheat/~~.");
            q.location=dst;
            pendingViolation={true,name,Intent::Deliberate,"self_teleport",src,dst,true,turn};
            log.push_back(name+": "+src+" ~~> "+dst+".");
            finishAction(q,"move");
            return;
        }
        if(!canMove(src,dst)){
            const auto& s=loc(src);
            const auto& d=loc(dst);
            // A reachable ground-level attempt to enter a house with a closed/locked
            // destination door is stopped at that house's outside position.
            if(s.z==1 && d.kind==LocKind::HouseInside &&
               (doors[d.house]==DoorState::Closed || doors[d.house]==DoorState::Locked) &&
               canMove(src,outside(d.house))){
                q.location=outside(d.house);
                log.push_back(name+": "+src+" -> "+q.location+" (destination door stops entry)." );
                finishAction(q,"move");
                return;
            }
            if(violationIntent==Intent::Accidental){
                q.location=dst;
                pendingViolation={true,name,Intent::Accidental,"self_teleport",src,dst,true,turn};
                log.push_back(name+": "+src+" -> "+dst+".");
                finishAction(q,"move");
                return;
            }
            throw RuleError("Illegal one-step move: "+src+" -> "+dst+".");
        }
        q.location=dst;
        log.push_back(name+": "+src+" -> "+dst+".");
        finishAction(q,"move");
    }
    void move(const string& name,const string& dst){moveImpl(name,dst,nullopt);}
    void ordinaryMove(const string& name,const string& dst){moveImpl(name,dst,Intent::Accidental);}
    void deliberateMove(const string& name,const string& dst){moveImpl(name,dst,Intent::Deliberate);}
    void jump31(const string& name){Player& q=beginAction(name,"jump31");if(q.location!=tower(3))throw RuleError("Direct jump31 is only available from tower.3.");q.location=tower(1);q.hp-=1;log.push_back(name+" jumps tower.3 -> tower.1 and loses 1 HP.");finishAction(q,"jump31");}
    void wake(const string& name){Player& q=beginAction(name,"wake",true);if(q.stun<=0)throw RuleError("No stun to wake from.");q.stun--;q.lastOwnAction="wake";log.push_back(name+" wakes once -> S="+to_string(q.stun)+", M="+to_string(q.stunCap)+".");}

    Item& getKnife(const string& name){Player& q=beginAction(name,"get_knife");Item x=makeItem(ItemKind::Knife);if(q.lastOwnAction=="get_knife")x.knifeMode=KnifeMode::Flying;q.inventory.push_back(x);log.push_back(name+" acquires "+q.inventory.back().label()+".");finishAction(q,"get_knife");return q.inventory.back();}
    Item& getGun(const string& name){Player& q=beginAction(name,"get_gun");q.inventory.push_back(makeItem(ItemKind::Gun));log.push_back(name+" acquires "+q.inventory.back().label()+".");finishAction(q,"get_gun");return q.inventory.back();}
    Item& getBullet(const string& name){Player& q=beginAction(name,"get_bullet");q.inventory.push_back(makeItem(ItemKind::Bullet));log.push_back(name+" acquires "+q.inventory.back().label()+".");finishAction(q,"get_bullet");return q.inventory.back();}

    void convertKnife(const string& name,int id){Player& q=beginAction(name,"convert");Item& k=item(q,id);if(k.kind!=ItemKind::Knife)throw RuleError("Target item is not a knife.");k.knifeMode=(k.knifeMode==KnifeMode::Normal?KnifeMode::Flying:KnifeMode::Normal);log.push_back(name+" toggles "+k.label()+".");finishAction(q,"convert");}

    Item& combineAP(const string& name,int a,int b){Player& q=beginAction(name,"combine");if(a==b)throw RuleError("Two distinct ordinary bullets are required.");Item x=item(q,a),y=item(q,b);if(x.kind!=ItemKind::Bullet||y.kind!=ItemKind::Bullet||x.ammoType!=AmmoType::Normal||y.ammoType!=AmmoType::Normal)throw RuleError("AP requires two unloaded ordinary bullets.");eraseItem(q,a);eraseItem(q,b);Item ap=makeItem(ItemKind::Bullet);ap.ammoType=AmmoType::AP;q.inventory.push_back(ap);log.push_back(name+" combines two ordinary bullets into "+q.inventory.back().label()+".");finishAction(q,"combine");return q.inventory.back();}

    void loadGun(const string& name,int gid,int bid){Player& q=beginAction(name,"load");Item& g=item(q,gid);if(g.kind!=ItemKind::Gun)throw RuleError("First item is not a gun.");Item b=item(q,bid);if(b.kind!=ItemKind::Bullet)throw RuleError("Second item is not an unloaded bullet.");if(g.loaded.size()>=2)throw RuleError("A gun can hold at most two rounds.");AmmoType t=b.ammoType;g.loaded.push_back(t);eraseItem(q,bid);log.push_back(name+" loads "+ammoName(t)+" into gun#"+to_string(gid)+".");finishAction(q,"load");}

    void dropItems(const string& name,const vector<int>& ids){Player& q=beginAction(name,"drop");if(ids.empty())throw RuleError("Drop requires at least one item.");set<int> uniq(ids.begin(),ids.end());vector<Item> moved;for(int id:uniq)moved.push_back(item(q,id));for(int id:uniq)eraseItem(q,id);auto& pile=ground[q.location];pile.insert(pile.end(),moved.begin(),moved.end());vector<string> l;for(auto& x:moved)l.push_back(x.label());log.push_back(name+" drops ["+join(l,", ")+"].");finishAction(q,"drop");}
    void pickupAll(const string& name){Player& q=beginAction(name,"pickup");auto& pile=ground[q.location];if(pile.empty())throw RuleError("There are no ground items here.");vector<string> l;for(auto& x:pile){l.push_back(x.label());q.inventory.push_back(x);}pile.clear();log.push_back(name+" picks up all ground items: ["+join(l,", ")+"].");finishAction(q,"pickup");}
    void steal(const string& name,const string& target,int id){Player& q=beginAction(name,"steal");Player& t=p(target);requireAlive(t);if(q.location!=t.location)throw RuleError("Steal requires the same position.");Item x=item(t,id);eraseItem(t,id);q.inventory.push_back(x);log.push_back(name+" steals "+x.label()+" from "+target+".");finishAction(q,"steal");}

    void cultivate(const string& name,optional<KnifeMode> reward){Player& q=beginAction(name,"cultivate");bool hasWand=false;for(auto& x:q.inventory)if(x.kind==ItemKind::Wand)hasWand=true;if(!hasWand)throw RuleError("Cultivation requires carrying the wand.");int next=q.cultivationCount+1;if(next==1&&!reward)throw RuleError("First cultivation must choose normal or flying reward knife.");if(next>1&&reward)throw RuleError("Knife-mode choice exists only on the first cultivation.");q.cultivationCount=next;log.push_back(name+" performs cultivation #"+to_string(next)+".");if(next==1){Item k=makeItem(ItemKind::Knife);k.knifeMode=*reward;q.inventory.push_back(k);log.push_back(name+" receives special "+k.label()+".");}if(next==3){q.hp+=1;log.push_back(name+" gains +1 HP from third cultivation.");}finishAction(q,"cultivate");}

    void knifeAttack(const string& name,int id){Player& q=beginAction(name,"knife");Item& k=item(q,id);if(k.kind!=ItemKind::Knife||k.knifeMode!=KnifeMode::Normal)throw RuleError("Ordinary melee requires a normal-state knife.");auto victims=damagePosition(name,q.location,1);log.push_back(name+" knife-attacks position "+q.location+"; hit ["+join(victims,", ")+"].");finishAction(q,"knife");}
    void selfAttack(const string& name,int id){Player& q=beginAction(name,"self");Item& k=item(q,id);if(k.kind!=ItemKind::Knife||k.knifeMode!=KnifeMode::Normal)throw RuleError("Self-attack requires a normal-state knife.");q.hp-=1;log.push_back(name+" self-attacks for exactly 1 HP.");finishAction(q,"self");}
    void suplex(const string& name){Player& q=beginAction(name,"suplex");if(!q.raw())throw RuleError("Suplex is Raw-only.");vector<Player*> targets;for(auto& [n,t]:players)if(t.alive&&n!=name&&t.location==q.location)targets.push_back(&t);if(targets.empty())throw RuleError("No other living player is co-located.");log.push_back(name+" uses Raw suplex at "+q.location+".");for(auto* t:targets)applyStun(*t,2);finishAction(q,"suplex");}
    void pullDown(const string& name,const string& target){Player& q=beginAction(name,"pull");Player& t=p(target);requireAlive(t);const auto& lo=loc(q.location);const auto& up=loc(t.location);if(up.z!=lo.z+1||up.projection!=lo.projection)throw RuleError("Pull-down requires exact vertical correspondence, one floor apart.");string old=t.location;t.location=q.location;applyStun(t,1);log.push_back(name+" pulls "+target+" down from "+old+" to "+q.location+".");finishAction(q,"pull");}

    bool remoteGeometry(ItemKind k,const Location& s,const Location& d) const {
        if(s.key==d.key)return false;
        if(k==ItemKind::Knife)return s.z==d.z&&s.projection!=d.projection;
        if(k==ItemKind::Gun)return s.projection!=d.projection;
        return false;
    }
    bool houseEntryPath(const Location& dst, ItemKind k, const string& pen) const {
        string h=dst.house;
        if(pen=="door"||pen=="window") return k==ItemKind::Gun;
        if(doors.at(h)==DoorState::Open||doors.at(h)==DoorState::Destroyed)return true;
        if(windows.at(h)==WindowState::Destroyed)return true;
        return false;
    }

    void aim(const string& name,int wid,const string& target,const string& pen="") {
        Player& q=beginAction(name,"aim");Item& w=item(q,wid);const auto& s=loc(q.location);const auto& d=loc(target);
        if(w.kind==ItemKind::Knife){if(w.knifeMode!=KnifeMode::Flying)throw RuleError("Only a flying-state knife can Aim remotely.");}
        else if(w.kind!=ItemKind::Gun)throw RuleError("Only guns or flying knives can Aim.");
        if(!s.remoteAllowed())throw RuleError("Remote weapons cannot be used from inside a house.");
        if(!remoteGeometry(w.kind,s,d))throw RuleError("Remote geometry is not legal for this weapon.");
        if(d.kind==LocKind::HouseInside){if(w.kind==ItemKind::Knife&&!houseEntryPath(d,w.kind,pen))throw RuleError("Intact door/window blocks this flying-knife line.");if(w.kind==ItemKind::Gun&&!pen.empty()&&!houseEntryPath(d,w.kind,pen))throw RuleError("Invalid gun trajectory.");}
        else if(!pen.empty()) throw RuleError("via door/window is only valid when aiming at a house interior.");
        q.aim=Aim{w.kind,w.id,target,pen};log.push_back(name+" aims "+w.label()+" at "+target+(pen.empty()?"":" via "+pen)+".");finishAction(q,"aim");
    }

    void aimStructure(const string&,int,const string&,const string&){throw RuleError("Direct shooter -> door/window fire is forbidden. Aim at X.inside via door/window so the ordered entity line is explicit.");}

    void consumeAmmo(Item& g,AmmoType a){auto it=find(g.loaded.begin(),g.loaded.end(),a);if(it==g.loaded.end())throw RuleError("Selected ammunition is not loaded.");g.loaded.erase(it);}

    void fireGun(const string& name,int gid,AmmoType ammo){Player& q=beginAction(name,"fire");Item& g=item(q,gid);if(g.kind!=ItemKind::Gun)throw RuleError("Selected item is not a gun.");if(!q.aim||q.aim->weaponId!=gid)throw RuleError("This gun has no valid Aim.");if(find(g.loaded.begin(),g.loaded.end(),ammo)==g.loaded.end())throw RuleError("Selected ammunition is not loaded.");
        if(q.aim->target.rfind("@door:",0)==0||q.aim->target.rfind("@window:",0)==0)throw RuleError("Direct shooter -> door/window fire is forbidden; declare an interior trajectory via door/window.");
        const auto& s=loc(q.location);const auto& d=loc(q.aim->target);if(!s.remoteAllowed()||s.key==d.key)throw RuleError("Current environment/face-to-face position forbids remote fire.");if(!remoteGeometry(ItemKind::Gun,s,d))throw RuleError("Gun geometry is no longer legal at fire time.");string pen=q.aim->penetrate;
        if(d.kind==LocKind::HouseInside&&!pen.empty()){
            string h=d.house;vector<string> victims;consumeAmmo(g,ammo);
            if(pen=="door"){
                string out=outside(h);bool doorEntity=doors[h]==DoorState::Closed||doors[h]==DoorState::Locked;
                if(ammo==AmmoType::Normal){
                    if(hasDamageablePlayersAt(name,out))victims=damagePosition(name,out,1);
                    else if(doorEntity){doors[h]=DoorState::Destroyed;log.push_back(h+".door is the nearest entity and is permanently destroyed; the normal bullet stops.");}
                    else victims=damagePosition(name,d.key,1);
                }else{
                    auto v1=damagePosition(name,out,1);victims.insert(victims.end(),v1.begin(),v1.end());
                    if(doorEntity){doors[h]=DoorState::Destroyed;log.push_back(h+".door is permanently destroyed by AP penetration.");}
                    auto v2=damagePosition(name,d.key,1);victims.insert(victims.end(),v2.begin(),v2.end());
                }
                log.push_back(name+" fires "+ammoName(ammo)+" from gun#"+to_string(gid)+" along "+out+" -> "+h+".door -> "+d.key+"; hit players ["+join(victims,", ")+"].");finishAction(q,"fire");return;
            }
            bool windowEntity=windows[h]==WindowState::Intact;
            if(ammo==AmmoType::Normal){
                if(windowEntity){windows[h]=WindowState::Destroyed;log.push_back(h+".window is the nearest entity and is permanently destroyed; the normal bullet stops.");}
                else victims=damagePosition(name,d.key,1);
            }else{
                if(windowEntity){windows[h]=WindowState::Destroyed;log.push_back(h+".window is permanently destroyed by AP penetration.");}
                victims=damagePosition(name,d.key,1);
            }
            log.push_back(name+" fires "+ammoName(ammo)+" from gun#"+to_string(gid)+" along "+h+".window -> "+d.key+"; hit players ["+join(victims,", ")+"].");finishAction(q,"fire");return;
        }
        if(d.kind==LocKind::HouseInside) throw RuleError("House-interior bullet fire requires an explicit ordered trajectory: shoot via door or shoot via window.");
        consumeAmmo(g,ammo);auto victims=damagePosition(name,d.key,1);log.push_back(name+" fires "+ammoName(ammo)+" from gun#"+to_string(gid)+" at "+d.key+"; hit ["+join(victims,", ")+"].");finishAction(q,"fire");
    }

    void fireKnife(const string& name,int kid){Player& q=beginAction(name,"fire");Item k=item(q,kid);if(k.kind!=ItemKind::Knife||k.knifeMode!=KnifeMode::Flying)throw RuleError("Selected item is not a flying-state knife.");if(!q.aim||q.aim->weaponId!=kid)throw RuleError("This flying knife has no valid Aim.");const auto& s=loc(q.location);const auto& d=loc(q.aim->target);if(!s.remoteAllowed()||!remoteGeometry(ItemKind::Knife,s,d))throw RuleError("Flying-knife geometry is no longer legal.");if(d.kind==LocKind::HouseInside&&!houseEntryPath(d,ItemKind::Knife,""))throw RuleError("Intact door/window blocks the flying knife.");auto victims=damagePosition(name,d.key,1);eraseItem(q,kid);ground[d.key].push_back(k);q.aim.reset();log.push_back(name+" throws "+k.label()+" at "+d.key+"; hit ["+join(victims,", ")+"]. Knife lands there.");finishAction(q,"fire");}

    void dog(const string& name){Player& q=beginAction(name,"dog");if(!dogWindow.active||dogWindow.owner!=name)throw RuleError("No live Close-the-Door-and-Beat-the-Dog reaction belongs to this player.");string h=dogWindow.house,intr=dogWindow.intruder;if(name!=h)throw RuleError("Only the owner of this house may initiate Close-the-Door-and-Beat-the-Dog.");if(doors[h]==DoorState::Destroyed)throw RuleError("Destroyed door cannot support this reaction.");if(q.location!=inside(h)||p(intr).location!=outside(h))throw RuleError("The house owner must be the inside party and the intruder must be outside.");q.location=outside(h);p(intr).location=inside(h);doors[h]=DoorState::Closed;dogWindow.active=false;log.push_back(name+" uses Close-the-Door-and-Beat-the-Dog: owner -> outside, "+intr+" -> inside, door -> closed (not locked).");finishAction(q,"dog");}

    void rollbackPendingEffect(const PendingViolation& v){if(!v.active)return;if(v.type=="self_teleport"&&players.count(v.accused)){Player& q=players[v.accused];q.location=v.beforeLocation;log.push_back("Illegal self-teleport effect rolled back: "+v.accused+" -> "+v.beforeLocation+".");}}

    optional<CallbackResult> exOfficioIfNeeded(){
        if(!pendingViolation.active)return nullopt;
        PendingViolation v=pendingViolation;pendingViolation={};rollbackPendingEffect(v);Player& a=p(v.accused);addViolation(a);
        bool restore=v.intent==Intent::Accidental&&a.alive;if(restore)turn=v.turn;
        string rightRule=v.intent==Intent::Deliberate?"remains spent.":restore?"is restored.":"cannot be restored because the player is no longer eligible.";
        log.push_back("CALLBACK "+intentName(v.intent)+": factual violation counted; no Report HP penalty; original action right "+rightRule);
        return CallbackResult{v.accused,v.intent,restore};
    }

    void falseReport(const string& reporter,const string& accused){Player& r=p(reporter);requireAlive(r);r.hp-=0.5;log.push_back("False Report by "+reporter+" against "+accused+": reporter loses 0.5 HP; this is not a violation.");checkDeath(r);}

    void report(const string& reporter,const string& accused){
        if(reportCase.active) throw RuleError("A Report adjudication is already active.");
        Player& r=p(reporter);
        requireAlive(r);
        if(!players.count(accused)) throw RuleError("Unknown accused player.");
        if(!pendingViolation.active||pendingViolation.accused!=accused){falseReport(reporter,accused);return;}
        Intent in=pendingViolation.intent;
        reportCase={true,reporter,accused,in,pendingViolation,0,0,0,false};
        pendingViolation={};
        log.push_back(reporter+" Reports "+accused+". Point/RPS adjudication begins (intent="+intentName(in)+").");
    }

    static int rps(Throw a,Throw b){if(a==b)return 0;if((a==Throw::Rock&&b==Throw::Scissors)||(a==Throw::Paper&&b==Throw::Rock)||(a==Throw::Scissors&&b==Throw::Paper))return 1;return -1;}

    void resolveReport(bool reporterWon){ReportCase c=reportCase;reportCase={};Player& rep=p(c.reporter);Player& acc=p(c.accused);
        if(reporterWon){rollbackPendingEffect(c.violation);addViolation(acc);if(acc.alive){double penalty=c.intent==Intent::Accidental?1.0:2.5;acc.hp-=penalty;ostringstream o;o<<"Reporter wins factual adjudication: "<<c.accused<<" loses "<<penalty<<" HP; original action right "<<(c.intent==Intent::Accidental?"is restored.":"remains spent.");log.push_back(o.str());checkDeath(acc);}if(c.intent==Intent::Accidental&&acc.alive){restoredActionRight=acc.name;turn=c.violation.turn;} }
        else {addViolation(acc);if(rep.alive){rep.hp-=0.5;log.push_back("Accused wins C-class adjudication: accused gets no violation HP penalty; reporter loses 0.5 HP.");checkDeath(rep);}if(c.violation.canPreserveIfAccusedWins){log.push_back("Confirmed preservable C-class special case: illegal self-position teleport remains in effect.");}else rollbackPendingEffect(c.violation);}
    }

    void adjudicationRound(int res,const string& reporterGesture,const string& accusedGesture){auto& c=reportCase;c.rounds++;log.push_back("point round "+to_string(c.rounds)+": reporter="+reporterGesture+", accused="+accusedGesture+".");
        if(res>0){c.reporterWins++;resolveReport(true);return;}if(res<0)c.accusedWins++;
        if(c.deathMode){if(res<0)resolveReport(false);return;}
        if(c.rounds>=3){if(c.accusedWins>0){resolveReport(false);return;}c.deathMode=true;log.push_back("First three adjudication rounds were ties. Death mode: continue until the first non-tie.");}
    }

    void pointRound(Throw reporterThrow,Throw accusedThrow){
        if(!reportCase.active)throw RuleError("No active Report adjudication.");
        adjudicationRound(rps(reporterThrow,accusedThrow),throwName(reporterThrow),throwName(accusedThrow));
    }

    string compatExpected() const { static vector<string> s={"small-knife","rush-home","pants","finish"};return s.at(compat.step); }
    void compatAction(const string& actor,const string& token){
        if(phase!=Phase::Compatibility) throw RuleError("Compatibility phase is not active.");
        Player& q=p(actor);
        requireAlive(q);
        string t=lower(token);
        if(t=="knife"||t=="smallknife"||t=="small-knife") t="small-knife";
        if(t=="rush"||t=="rushhome"||t=="rush-home") t="rush-home";
        if(t!=compatExpected()) throw RuleError("Expected compatibility step: "+compatExpected()+".");
        // Compatibility is a jointly maintained sequence. A change in the
        // ordinary-contest winner does not reset or block cooperative progress.
        compat.lastContributor=actor;
        log.push_back(actor+" completes compatibility step ["+t+"].");
        if(t=="finish"){
            for(auto& [n,o]:players){
                if(n!=actor&&o.alive){
                    o.hp=0;
                    checkDeath(o);
                }
            }
            log.push_back(actor+" completes the classic 1v1 sequence and ends the opponent's life/HP.");
            phase=Phase::Standard;
            compat={};
        } else {
            compat.step++;
        }
    }
    void refuseCompat(const string& actor){if(phase!=Phase::Compatibility)throw RuleError("Compatibility phase is not active.");phase=Phase::Standard;compat={};log.push_back(actor+" refuses compatibility: prior classic progress is voided; Standard play begins and the same won action right is retained.");}

    optional<string> winnerTeam() const {set<string> aliveTeams;for(auto& [n,q]:players)if(q.alive)aliveTeams.insert(q.team);if(aliveTeams.size()==1)return *aliveTeams.begin();return nullopt;}

    string aimText(const Player& q) const {if(!q.aim)return "none";ostringstream o;o<<q.aim->target<<"/weapon#"<<q.aim->weaponId;if(!q.aim->penetrate.empty())o<<" via "<<q.aim->penetrate;return o.str();}

    string publicState() const {
        ostringstream o;o<<"\n=== OUR TOWN | turn "<<turn<<" | phase "<<(phase==Phase::Compatibility?"compatibility":"standard")<<" ===\n";
        for(auto& [n,q]:players){o<<left<<setw(10)<<n<<" team="<<setw(10)<<q.team<<" "<<(q.alive?"ALIVE":q.absent?"ABSENT/DQ":q.disqualified?"DQ":"DEAD")<<" HP="<<q.hp<<"/"<<q.initialHp<<" loc="<<q.location<<" S="<<q.stun<<" M="<<q.stunCap<<" V="<<q.violations<<" defaults="<<(q.language.parameterDefaults?"on":"off")<<" Raw="<<(q.raw()?"yes":"no")<<" cult="<<q.cultivationCount<<" Aim="<<aimText(q)<<" inv=[";for(size_t i=0;i<q.inventory.size();++i){if(i)o<<", ";o<<q.inventory[i].label();}o<<"]\n";}
        o<<"-- structures --\n";for(auto& [h,d]:doors)o<<h<<": door="<<doorName(d)<<" window="<<windowName(windows.at(h))<<"\n";
        o<<"-- ground items --\n";bool any=false;for(auto& [k,v]:ground)if(!v.empty()){any=true;o<<k<<": [";for(size_t i=0;i<v.size();++i){if(i)o<<", ";o<<v[i].label();}o<<"]\n";}if(!any)o<<"none\n";
        if(dogWindow.active)o<<"dog-window: owner="<<dogWindow.owner<<" intruder="<<dogWindow.intruder<<" house="<<dogWindow.house<<"\n";
        if(reportCase.active)o<<"report-case: reporter="<<reportCase.reporter<<" accused="<<reportCase.accused<<" rounds="<<reportCase.rounds<<" death-mode="<<(reportCase.deathMode?"yes":"no")<<"\n";
        return o.str();
    }
};

// ------------------------------ Terminal / parser ------------------------------
class Terminal {
    Game game;
    optional<string> actionActor;
    vector<Game> undoStack;
    bool quit=false;
public:
    explicit Terminal(Game g):game(std::move(g)){}

    static bool isMeta(const string& c){string x=lower(c);return x=="help"||x=="?"||x==":help"||x=="state"||x=="status"||x==":state"||x=="map"||x=="locations"||x=="log"||x==":log"||x=="items"||x=="me"||x=="undo"||x==":undo"||x=="language"||x=="lang"||x=="syntax"||x=="grammar"||x=="symbols"||x=="defaults"||x=="rules"||x=="quit"||x=="exit"||x==":quit";}

    string resolvePlayer(string t) const {
        t=trim(t);
        if(!t.empty()&&t[0]=='@')t=t.substr(1);
        if(game.players.count(t))return t;
        string lt=lower(t);
        for(const auto& [name,_]:game.players) if(lower(name)==lt) return name;
        throw RuleError("Unknown player: "+t);
    }
    string resolveHouse(string t) const {
        t=trim(t);
        if(!t.empty()&&t[0]=='^')t=t.substr(1);
        string lt=lower(t);
        for(string suf:{".door","/door",".house","/house"}){
            if(lt.size()>suf.size()&&lt.rfind(suf)==lt.size()-suf.size()){
                t=t.substr(0,t.size()-suf.size());
                lt=lower(t);
                break;
            }
        }
        if(game.players.count(t))return t;
        for(const auto& [name,_]:game.players) if(lower(name)==lt) return name;
        throw RuleError("Unknown house: "+t);
    }

    string resolveLocation(string t) const {
        t=trim(t); if(!t.empty()&&t[0]=='^')t=t.substr(1); string l=lower(t);
        replace(l.begin(),l.end(),'/',':');
        if(game.locations.count(t)) return t;
        if(game.locations.count(l)) return l;
        if(l=="t1"||l=="tower1"||l=="tower.1"||l=="tower:1")return Game::tower(1);
        if(l=="t2"||l=="tower2"||l=="tower.2"||l=="tower:2")return Game::tower(2);
        if(l=="t3"||l=="tower3"||l=="tower.3"||l=="tower:3")return Game::tower(3);
        if(l=="arena"||l=="church")return l;
        for(auto& [h,p]:game.players){string a=lower(h);set<string> ins={a,a+":in",a+":inside",a+".in",a+".inside"};set<string> out={a+":out",a+":outside",a+".out",a+".outside",a+"-out"};set<string> roof={a+":roof",a+".roof",a+":r",a+".r"};if(ins.count(l))return Game::inside(h);if(out.count(l))return Game::outside(h);if(roof.count(l))return Game::roof(h);}
        throw RuleError("Unknown location: "+t+". Use 'map'.");
    }

    static AmmoType parseAmmo(string t){t=lower(t);if(t=="n"||t=="normal"||t=="std")return AmmoType::Normal;if(t=="ap"||t=="armor-piercing"||t=="piercing")return AmmoType::AP;throw RuleError("Ammo must be normal|n or ap.");}
    static KnifeMode parseKnifeMode(string t){t=lower(t);if(t=="n"||t=="normal")return KnifeMode::Normal;if(t=="f"||t=="fly"||t=="flying")return KnifeMode::Flying;throw RuleError("Knife mode must be normal|n or flying|f.");}
    static Throw parseThrow(string t){t=lower(t);if(!t.empty()&&t[0]=='\'')t=t.substr(1);if(t=="r"||t=="rock")return Throw::Rock;if(t=="p"||t=="paper")return Throw::Paper;if(t=="s"||t=="scissors"||t=="scissor")return Throw::Scissors;throw RuleError("Throw must be rock/r, paper/p, or scissors/s.");}

    int resolveItem(const string& actor,string tok,optional<ItemKind> kind=nullopt,optional<KnifeMode> km=nullopt,optional<AmmoType> at=nullopt) const {
        const Player& p=game.p(actor);tok=lower(trim(tok));if(!tok.empty()&&tok[0]=='#')tok=tok.substr(1);
        if(!tok.empty()&&all_of(tok.begin(),tok.end(),::isdigit)){int id=stoi(tok);const Item& x=game.item(p,id);if(kind&&x.kind!=*kind)throw RuleError("Item #"+to_string(id)+" has the wrong kind.");if(km&&(x.kind!=ItemKind::Knife||x.knifeMode!=*km))throw RuleError("Knife mode mismatch.");if(at&&(x.kind!=ItemKind::Bullet||x.ammoType!=*at))throw RuleError("Bullet type mismatch.");return id;}
        int ordinal=1;auto lb=tok.find('['),rb=tok.find(']');if(lb!=string::npos&&rb==tok.size()-1){ordinal=stoi(tok.substr(lb+1,rb-lb-1));tok=tok.substr(0,lb);}if(tok=="gun")kind=ItemKind::Gun;else if(tok=="knife"||tok=="knife/n"||tok=="nknife"||tok=="normal-knife"){kind=ItemKind::Knife;if(tok!="knife")km=KnifeMode::Normal;}else if(tok=="knife/f"||tok=="fknife"||tok=="flying-knife"){kind=ItemKind::Knife;km=KnifeMode::Flying;}else if(tok=="bullet"||tok=="ammo"){kind=ItemKind::Bullet;}else if(tok=="ap"){kind=ItemKind::Bullet;at=AmmoType::AP;}else if(tok=="wand")kind=ItemKind::Wand;else throw RuleError("Cannot resolve item selector: "+tok);
        int seen=0;for(auto& x:p.inventory){if(kind&&x.kind!=*kind)continue;if(km&&(x.kind!=ItemKind::Knife||x.knifeMode!=*km))continue;if(at&&(x.kind!=ItemKind::Bullet||x.ammoType!=*at))continue;if(++seen==ordinal)return x.id;}throw RuleError("No carried item matches selector.");
    }

    string adjacentHouse(const string& actor) const {
        const auto& l=game.loc(game.p(actor).location);
        if((l.kind==LocKind::HouseInside||l.kind==LocKind::HouseOutside)&&!l.house.empty())return l.house;
        throw RuleError("No house default is available here; name the house explicitly.");
    }

    int defaultAimedWeapon(const string& actor) const {
        const Player& q=game.p(actor);
        if(!q.aim)throw RuleError("No aimed weapon is available as the default.");
        return q.aim->weaponId;
    }

    vector<int> firstItems(const string& actor,ItemKind kind,int count,optional<KnifeMode> km=nullopt,optional<AmmoType> at=nullopt) const {
        vector<int> out;
        for(const auto& x:game.p(actor).inventory){
            if(x.kind!=kind)continue;
            if(km&&(x.kind!=ItemKind::Knife||x.knifeMode!=*km))continue;
            if(at&&(x.kind!=ItemKind::Bullet||x.ammoType!=*at))continue;
            out.push_back(x.id);if((int)out.size()==count)break;
        }
        if((int)out.size()!=count)throw RuleError("Not enough matching carried items for the contextual default.");
        return out;
    }

    string defaultPullTarget(const string& actor) const {
        const Player& q=game.p(actor);const auto& lo=game.loc(q.location);vector<string> candidates;
        for(const auto& [n,t]:game.players)if(n!=actor&&t.alive){const auto& up=game.loc(t.location);if(up.z==lo.z+1&&up.projection==lo.projection)candidates.push_back(n);}
        if(candidates.size()!=1)throw RuleError("Pull target default requires exactly one eligible player; name the target.");
        return candidates.front();
    }

    void requireParameterDefaults(const string& actor,const string& omitted) const {
        if(!game.p(actor).language.parameterDefaults)
            throw RuleError(actor+" disabled parameter defaults; explicitly provide "+omitted+".");
    }

    static bool isCompatWord(const string& t){string x=lower(t);return x=="knife"||x=="smallknife"||x=="small-knife"||x=="rush"||x=="rushhome"||x=="rush-home"||x=="pants"||x=="finish";}
    static string compatWord(string t){t=lower(t);if(t=="knife"||t=="smallknife")return "small-knife";if(t=="rush"||t=="rushhome")return "rush-home";return t;}

    ActionCommand normalizeAction(string line) const {
        line=canonicalPunctuation(trim(line));
        auto parts=split_ws(fieldSeparated(line));
        if(parts.empty())throw RuleError("Empty action.");
        string c=lower(parts[0]);

        // Postfix ? is the compatibility-proposal operator.
        if(parts.size()==1&&!c.empty()&&c.back()=='?'){
            string base=c.substr(0,c.size()-1);
            if(base=="compat"||base=="cs")return {"compat",{}};
            if(!isCompatWord(base))throw RuleError("Postfix ? proposes a compatibility step: knife? | rush? | pants? | finish?.");
            return {"compat",{compatWord(base)}};
        }
        if((c=="?"||c=="propose")&&parts.size()==2&&isCompatWord(parts[1]))return {"compat",{compatWord(parts[1])}};

        // Prefix/postfix ! executes an action. With an item it means fire; with
        // a standard action word it means execute that action using defaults.
        if(c=="!"){vector<string> a(parts.begin()+1,parts.end());return {"fire",a};}
        if(parts.size()>=1&&!c.empty()&&c.back()=='!'){
            string base=parts[0].substr(0,parts[0].size()-1),b=lower(base);
            vector<string> tail(parts.begin()+1,parts.end());
            if(b=="knife"||b=="stab")return {"knife",tail};
            if(b=="self"||b=="suplex"||b=="dog"||b=="wake")return {b,tail};
            tail.insert(tail.begin(),base);return {"fire",tail};
        }

        // Compact symbolic layer.
        if(c.rfind("->",0)==0&&c.size()>2)return {"move",{parts[0].substr(2)}};
        if(c.size()>1&&c[0]=='>'&&c[1]!='>')return {"move",{parts[0].substr(1)}};
        if(c=="+&*"||c=="+*")return {"pickup",{}};
        if(c.rfind("+@",0)==0)return {"symbolic-steal",{parts[0]}};
        if(c[0]=='+'&&c.size()>1){string x=parts[0].substr(1);if(!x.empty()&&x[0]=='#')x=x.substr(1);return {"get",{x}};}
        if(c.rfind("~#",0)==0)return {"convert",{parts[0].substr(2)}};
        if(c=="~knife"||c=="knife~")return {"convert",{"knife"}};
        if(c=="~s")return {"wake",{}};
        if(c=="~"||c=="~compat"||c=="compat~")return {"refuse",{}};
        if(c.rfind("~~>",0)==0){vector<string> a;if(c.size()>3)a.push_back(parts[0].substr(3));for(size_t i=1;i<parts.size();++i)a.push_back(parts[i]);return {"marked-move",a};}
        if(c.rfind("~>",0)==0){vector<string> a;if(c.size()>2)a.push_back(parts[0].substr(2));for(size_t i=1;i<parts.size();++i)a.push_back(parts[i]);return {"marked-move",a};}
        if(c=="-#*"||c=="-*")return {"drop",{"all"}};
        if(c[0]=='-'&&c.size()>1)return {"symbolic-drop",parts};
        if(c=="!*")return {"suplex",{}};
        if(c=="!!door"||c=="door!!")return {"dog",{}};
        if(c.rfind("!#",0)==0){vector<string> a={parts[0].substr(2)};for(size_t i=1;i<parts.size();++i)a.push_back(parts[i]);return {"fire",a};}
        if(c.rfind("\\@",0)==0||c.rfind("<@",0)==0)return {"pull",{parts[0].substr(2)}};

        // A bare location is an implicit move.
        if(parts.size()==1){try{return {"move",{resolveLocation(parts[0])}};}catch(const RuleError&){} }

        // Property/direction variants: door B open | B door open | B open door.
        if(c=="door"&&parts.size()==3)return {lower(parts[2]),{parts[1]}};
        if(parts.size()==3&&lower(parts[1])=="door")return {lower(parts[2]),{parts[0]}};
        if(parts.size()==3&&lower(parts[2])=="door"&&(lower(parts[1])=="open"||lower(parts[1])=="close"||lower(parts[1])=="lock"))return {lower(parts[1]),{parts[0]}};
        if(parts.size()==2&&(lower(parts[1])=="open"||lower(parts[1])=="close"||lower(parts[1])=="lock"))return {lower(parts[1]),{parts[0]}};

        // Object-first variants: B.in move | gun aim B.out | gun fire ap.
        if(parts.size()>=2){
            string op=lower(parts[1]);
            if(op=="move"||op=="go")return {"move",{parts[0]}};
            if(op=="aim"){vector<string> a={parts[0]};for(size_t i=2;i<parts.size();++i)a.push_back(parts[i]);return {"aim",a};}
            if(op=="fire"||op=="shoot"){vector<string> a={parts[0]};for(size_t i=2;i<parts.size();++i)a.push_back(parts[i]);return {"fire",a};}
            if(op=="convert"||op=="toggle")return {"convert",{parts[0]}};
            if(op=="pull")return {"pull",{parts[0]}};
        }

        static const map<string,string> aliases={
            {"mv","move"},{"go","move"},{"walk","move"},{"run","move"},{"j31","jump31"},{"jump","jump31"},
            {"o","open"},{"c","close"},{"l","lock"},{"ctdbd","dog"},{"w","wake"},{"take-new","get"},
            {"toggle","convert"},{"switch","convert"},{"ap","combine"},{"ld","load"},{"pick","pickup"},{"collect","pickup"},
            {"take","steal"},{"cult","cultivate"},{"wand","cultivate"},{"stab","knife"},{"slash","knife"},{"selfhit","self"},
            {"sx","suplex"},{"drag","pull"},{"a","aim"},{"ad","aimdoor"},{"aw","aimwindow"},{"shoot","fire"},{"cs","compat"}
        };
        if(auto it=aliases.find(c);it!=aliases.end())c=it->second;
        vector<string> args(parts.begin()+1,parts.end());

        // Natural-language filler words have no semantic weight.
        if(c=="move"&&!args.empty()&&lower(args[0])=="to")args.erase(args.begin());
        if(c=="aim"&&args.size()>=2&&lower(args[1])=="at")args.erase(args.begin()+1);
        if(c=="fire"&&args.size()>=2&&lower(args[1])=="with")args.erase(args.begin()+1);
        if(c=="compat"&&!args.empty())args[0]=compatWord(args[0]);
        return {c,args};
    }

    void printHelp() const {
        cout << R"HELP(
=== Our Town Language OTL/1.1 ===
Every accepted surface form is normalized to one canonical action before rules execute.
ASCII and full-width ！ ？ ～ ｜ ， ： （ ） ＃ ＋ － ＞ ＜ ＠ are equivalent.

Action right
  A | @A | win A | grant A | >>A
  A -> move B.in | win A -> B.in

Core symbols
  ?  compatibility proposal: knife? | rush? | pants? | finish?
  !  execute/fire: knife! | gun! | #12! | ! | !#12
  ~  reverse/refuse: ~knife | ~#12 | ~s | ~compat | ~
  |  field separator: aim|gun|B.in|door
  +  acquire/pick: +knife | +gun | +bullet | +* | +@B/#12
  -  drop: -#12 | -knife | -*
  >  ordinary move: >B.in | ->B.in (illegal result derives accidental)
  ~~> marked illegal move: ~~>B.in | ~>B.in | cheat B.in (derives deliberate)
  @/#/^  player / item / location sigils

Movement and structures
  move B.in | mv to B.in | B.in move | B.in | >B/in
  open B | door B open | B door open | B open door
  open | close | lock             (house defaults to actor's adjacent house)
  jump31 | jump | j31
  dog | ctdbd | !!door

Items
  get [knife] | +knife            (omitted acquisition defaults to knife)
  convert [knife] | ~knife | ~#12
  combine [bullet bullet]          (omitted selectors use first two ordinary bullets)
  load [gun] [bullet]              (omitted selectors use first compatible items)
  drop [all|items...] | -* | -#3|-#8
  pickup | +*
  steal B [item] | +@B/#12         (omitted item uses target's first item)
  selectors: #12 | gun | gun[2] | knife/n | knife/f | bullet | ap | wand

Combat and control
  knife [normal-knife] | knife!
  self [normal-knife]
  suplex | !*
  pull [player] | <@B              (omission requires one unique eligible target)
  wake | ~s

Aim and fire
  aim [weapon] B.in [via door|window]
  shoot [weapon] [normal|ap] via door|window
  fire [aimed-weapon] [normal|ap] | ! | gun! | #12!
  throw [aimed-flying-knife]
  Direct shooter -> door/window fire is rejected.
  Door line: shooter -> X.out people -> X.door -> X.in people.
  Window line: shooter -> X.window -> X.in people.
  Normal stops at the nearest nonempty entity layer; AP hits every layer.

Cultivation / violation / Report
  cultivate [normal|flying]        (first omitted choice defaults to normal)
  cheat B.roof | teleport B.roof | ~~>B.roof | ~>B.roof
  report A on B | rep A B | @A!@B
  point r s | rps rock scissors | (r:s)
  Intent cannot be typed: ordinary syntax derives accidental; marked syntax derives deliberate.
  Report availability is never announced. Entering the next contest winner triggers CALLBACK.

1v1 compatibility
  knife? -> rush? -> pants? -> finish?
  Either player may contribute the next expected step.
  refuse | ~compat | ~              (switches to Standard; action right retained)

Free shell statements
  state | me | map | log [20] | undo | language | symbols | defaults | help | quit
  'defaults' shows each player's immutable pre-match parameter-default setting.

Inactive by explicit design in this profile: Church prayer table, identity victory,
and load/defend/fire Report. Church remains an ordinary map location.
==================================
)HELP";
    }

    void printLanguage() const {
        cout<<"language OTL version 1.1; profile core; report point; victory team-elimination; "
              "church ordinary-location; identity off; ldf-report off;\n";
        cout<<"pipeline: Unicode punctuation -> tokens -> aliases/object-order -> defaults -> canonical action -> rule transaction.\n";
    }

    void printMap() const {
        cout<<"Locations:\n  tower.1 / tower.2 / tower.3 / arena / church\n";
        for(auto& [h,p]:game.players)cout<<"  "<<h<<".in / "<<h<<".out / "<<h<<".roof  (also "<<h<<":inside etc.)\n";
    }
    void printDefaultSettings() const {cout<<"Per-player parameter defaults:\n";for(const auto& [name,q]:game.players)cout<<"  "<<name<<" = "<<(q.language.parameterDefaults?"on":"off")<<"\n";}
    void printMe(const string& a) const {cout<<game.p(a).name<<" => "<<game.publicState();}
    void printLog(int n=20) const {int s=max(0,(int)game.log.size()-n);for(int i=s;i<(int)game.log.size();++i)cout<<"  ["<<i+1<<"] "<<game.log[i]<<"\n";}

    bool meta(const vector<string>& parts) {
        if(parts.empty()) return true;
        string c=lower(parts[0]);
        if(c=="help"||c=="?"||c==":help"){printHelp();return true;}
        if(c=="defaults"){printDefaultSettings();return true;}
        if(c=="language"||c=="lang"||c=="syntax"||c=="grammar"||c=="symbols"||c=="rules"){printLanguage();cout<<"Use 'help' for the executable surface forms; LANGUAGE.md contains the normative grammar and type system.\n";return true;}
        if(c=="state"||c=="status"||c==":state"){cout<<game.publicState();return true;}
        if(c=="map"||c=="locations"){printMap();return true;}
        if(c=="log"||c==":log"){int n=20;if(parts.size()>1)n=stoi(parts[1]);printLog(n);return true;}
        if(c=="me"||c=="items"){if(actionActor)printMe(*actionActor);else cout<<"No current action-right holder.\n";return true;}
        if(c=="undo"||c==":undo"){if(undoStack.empty())cout<<"Nothing to undo.\n";else{game=undoStack.back();undoStack.pop_back();actionActor.reset();cout<<"Last successful state transition undone.\n";}return true;}
        if(c=="quit"||c=="exit"||c==":quit"){quit=true;return true;}
        return false;
    }

    bool grant(const string& actor) {
        string a=resolvePlayer(actor);if(!game.p(a).alive)throw RuleError(a+" cannot receive an action right because they are not alive.");
        size_t callbackLog=game.log.size();
        auto callback=game.exOfficioIfNeeded();
        if(callback){
            cout<<"CALLBACK:\n";
            for(size_t i=callbackLog;i<game.log.size();++i)cout<<"  - "<<game.log[i]<<"\n";
            if(callback->restoreOriginalActionRight){
                actionActor=callback->accused;
                cout<<"Action right CALLBACK -> "<<callback->accused<<". Submitted next-contest winner "<<a<<" is not applied.\n";
                return false;
            }
        }
        if(!game.p(a).alive) throw RuleError(a+" became ineligible during ex-officio correction and cannot receive this action right.");
        if(game.dogWindow.active && game.dogWindow.owner!=a) {
            game.log.push_back("Close-the-Door-and-Beat-the-Dog window expired because the next contest was won by "+a+".");game.dogWindow.active=false;
        }
        actionActor=a;cout<<"Action right -> "<<a<<".";if(game.p(a).stun>0)cout<<"  S="<<game.p(a).stun<<": wake only.";if(game.dogWindow.active&&game.dogWindow.owner==a)cout<<"  Dog reaction is available now.";cout<<"\n";return true;
    }

    bool executeAction(const string& actor,string line) {
        line=canonicalPunctuation(trim(line));if(line.empty())return false;
        auto rawParts=split_ws(fieldSeparated(line));if(meta(rawParts))return false;
        Game before=game;size_t oldLog=game.log.size();
        try {
            ActionCommand command=normalizeAction(line);
            string c=command.verb;
            vector<string> parts={c};parts.insert(parts.end(),command.args.begin(),command.args.end());

            if(game.phase==Phase::Compatibility && c!="compat" && c!="cs" && c!="refuse")
                throw RuleError("Classic 1v1 compatibility is active. Use knife? | rush? | pants? | finish?, or ~ to refuse.");

            if(c=="move"){if(parts.size()!=2)throw RuleError("Usage: move <location>");game.ordinaryMove(actor,resolveLocation(parts[1]));}
            else if(c=="jump31"){if(parts.size()!=1)throw RuleError("jump31 takes no argument.");game.jump31(actor);}
            else if(c=="open"||c=="close"||c=="lock"){
                if(parts.size()>2)throw RuleError(c+" accepts at most one house.");
                if(parts.size()==1)requireParameterDefaults(actor,"the house");
                string h=parts.size()==2?resolveHouse(parts[1]):adjacentHouse(actor);
                if(c=="open")game.openDoor(actor,h);else if(c=="close")game.closeDoor(actor,h);else game.lockDoor(actor,h);
            }
            else if(c=="dog")game.dog(actor);
            else if(c=="wake")game.wake(actor);
            else if(c=="get"){
                if(parts.size()==1)requireParameterDefaults(actor,"the item kind");
                string x=parts.size()>1?lower(parts[1]):"knife";if(parts.size()>2)throw RuleError("Usage: get [knife|gun|bullet]");if(!x.empty()&&x[0]=='#')x=x.substr(1);
                if(x=="knife"||x=="k")game.getKnife(actor);else if(x=="gun"||x=="g")game.getGun(actor);else if(x=="bullet"||x=="ammo"||x=="b")game.getBullet(actor);else throw RuleError("get supports knife, gun, bullet.");
            }
            else if(c=="convert"){if(parts.size()>2)throw RuleError("Usage: convert [knife]");if(parts.size()==1)requireParameterDefaults(actor,"the knife selector");string selector=parts.size()==2?parts[1]:"knife";game.convertKnife(actor,resolveItem(actor,selector,ItemKind::Knife));}
            else if(c=="combine"){
                int a,b;if(parts.size()==1){requireParameterDefaults(actor,"two ordinary bullet selectors");auto ids=firstItems(actor,ItemKind::Bullet,2,nullopt,AmmoType::Normal);a=ids[0];b=ids[1];}
                else if(parts.size()==3){a=resolveItem(actor,parts[1],ItemKind::Bullet,nullopt,AmmoType::Normal);b=resolveItem(actor,parts[2],ItemKind::Bullet,nullopt,AmmoType::Normal);}
                else throw RuleError("Usage: combine [ordinary-bullet ordinary-bullet]");
                game.combineAP(actor,a,b);
            }
            else if(c=="load"){
                int gid=0,bid=0;
                auto defaultGun=[&](){for(const auto& x:game.p(actor).inventory)if(x.kind==ItemKind::Gun&&x.loaded.size()<2)return x.id;throw RuleError("No carried gun with chamber capacity is available.");};
                if(parts.size()==1){requireParameterDefaults(actor,"the gun and bullet selectors");gid=defaultGun();bid=resolveItem(actor,"bullet",ItemKind::Bullet);}
                else if(parts.size()==2){requireParameterDefaults(actor,"the omitted gun or bullet selector");bool isGun=true;try{gid=resolveItem(actor,parts[1],ItemKind::Gun);}catch(const RuleError&){isGun=false;}if(isGun)bid=resolveItem(actor,"bullet",ItemKind::Bullet);else{bid=resolveItem(actor,parts[1],ItemKind::Bullet);gid=defaultGun();}}
                else if(parts.size()==3){gid=resolveItem(actor,parts[1],ItemKind::Gun);bid=resolveItem(actor,parts[2],ItemKind::Bullet);}
                else throw RuleError("Usage: load [gun] [bullet]");
                game.loadGun(actor,gid,bid);
            }
            else if(c=="drop"||c=="symbolic-drop"){
                if(parts.size()==1)requireParameterDefaults(actor,"all or explicit item selectors");
                vector<int> ids;bool all=parts.size()==1||(parts.size()>1&&(lower(parts[1])=="all"||parts[1]=="*"));
                if(all){for(const auto& x:game.p(actor).inventory)ids.push_back(x.id);}else for(size_t i=1;i<parts.size();++i){string t=parts[i];if(!t.empty()&&t[0]=='-')t=t.substr(1);ids.push_back(resolveItem(actor,t));}game.dropItems(actor,ids);
            }
            else if(c=="pickup")game.pickupAll(actor);
            else if(c=="steal"){
                if(parts.size()<2||parts.size()>3)throw RuleError("Usage: steal <player> [item]");
                string target=resolvePlayer(parts[1]);int id;
                if(parts.size()==3)id=resolveItem(target,parts[2]);else{requireParameterDefaults(actor,"the item selector");if(game.p(target).inventory.empty())throw RuleError("Target carries no item.");id=game.p(target).inventory.front().id;}game.steal(actor,target,id);
            }
            else if(c=="symbolic-steal"){
                string z=parts.at(1);auto slash=z.find('/');if(slash==string::npos)throw RuleError("Symbolic steal: +@B/#12");string target=resolvePlayer(z.substr(2,slash-2));string it=z.substr(slash+1);if(it.empty()){requireParameterDefaults(actor,"the item selector");if(game.p(target).inventory.empty())throw RuleError("Target carries no item.");}int id=it.empty()?game.p(target).inventory.front().id:resolveItem(target,it);game.steal(actor,target,id);
            }
            else if(c=="cultivate"){
                optional<KnifeMode> m;if(parts.size()>2)throw RuleError("Usage: cultivate [normal|flying]");if(parts.size()==2)m=parseKnifeMode(parts[1]);else if(game.p(actor).cultivationCount==0){requireParameterDefaults(actor,"normal or flying for first cultivation");m=KnifeMode::Normal;}game.cultivate(actor,m);
            }
            else if(c=="knife"){if(parts.size()>2)throw RuleError("Usage: knife [normal-knife]");if(parts.size()==1)requireParameterDefaults(actor,"the normal-knife selector");string s=parts.size()==2?parts[1]:"knife/n";game.knifeAttack(actor,resolveItem(actor,s,ItemKind::Knife,KnifeMode::Normal));}
            else if(c=="self"){if(parts.size()>2)throw RuleError("Usage: self [normal-knife]");if(parts.size()==1)requireParameterDefaults(actor,"the normal-knife selector");string s=parts.size()==2?parts[1]:"knife/n";game.selfAttack(actor,resolveItem(actor,s,ItemKind::Knife,KnifeMode::Normal));}
            else if(c=="suplex")game.suplex(actor);
            else if(c=="pull"){if(parts.size()>2)throw RuleError("Usage: pull [player]");if(parts.size()==1)requireParameterDefaults(actor,"the target player");string target=parts.size()==2?resolvePlayer(parts[1]):defaultPullTarget(actor);game.pullDown(actor,target);}
            else if(c=="aim"){
                if(parts.size()<2)throw RuleError("Usage: aim [weapon] <location> [via door|window]");
                int id;string targetToken;size_t extra;bool firstIsLocation=true;try{resolveLocation(parts[1]);}catch(const RuleError&){firstIsLocation=false;}
                if(firstIsLocation){requireParameterDefaults(actor,"the weapon selector");targetToken=parts[1];extra=2;try{id=resolveItem(actor,"gun",ItemKind::Gun);}catch(const RuleError&){id=resolveItem(actor,"knife/f",ItemKind::Knife,KnifeMode::Flying);}}
                else{if(parts.size()<3)throw RuleError("Explicit weapon requires a target location.");id=resolveItem(actor,parts[1]);targetToken=parts[2];extra=3;}
                string pen;if(parts.size()>extra){if(lower(parts[extra])=="via"&&parts.size()>extra+1)pen=lower(parts[extra+1]);else pen=lower(parts[extra]);}
                if(!pen.empty()&&pen!="door"&&pen!="window")throw RuleError("Penetration path must be door or window.");
                game.aim(actor,id,resolveLocation(targetToken),pen);
            }
            else if(c=="aimdoor"||c=="aimwindow"){
                if(parts.size()<2||parts.size()>3)throw RuleError("Usage: "+c+" [gun] <house>");
                int gid;string h;if(parts.size()==2){requireParameterDefaults(actor,"the gun selector");gid=resolveItem(actor,"gun",ItemKind::Gun);h=resolveHouse(parts[1]);}else{gid=resolveItem(actor,parts[1],ItemKind::Gun);h=resolveHouse(parts[2]);}game.aimStructure(actor,gid,h,c=="aimdoor"?"door":"window");
            }
            else if(c=="fire"){
                vector<string> args(parts.begin()+1,parts.end());optional<string> route;
                for(size_t i=0;i<args.size();++i)if(lower(args[i])=="via"){
                    if(route||i+1>=args.size())throw RuleError("Use exactly one trajectory: via door or via window.");
                    route=lower(args[i+1]);if(*route!="door"&&*route!="window")throw RuleError("Trajectory must be via door or via window.");
                    args.erase(args.begin()+i,args.begin()+i+2);break;
                }
                if(args.size()>2)throw RuleError("Usage: shoot [gun|flying-knife] [normal|ap] [via door|window]");
                if(args.empty())requireParameterDefaults(actor,"the aimed weapon selector");
                int id=!args.empty()?resolveItem(actor,args[0]):defaultAimedWeapon(actor);const Item& x=game.item(game.p(actor),id);
                if(route){if(x.kind!=ItemKind::Gun)throw RuleError("via door/window is a bullet trajectory, not a flying-knife trajectory.");if(!game.p(actor).aim||game.p(actor).aim->weaponId!=id)throw RuleError("The selected gun has no current Aim.");const auto& target=game.loc(game.p(actor).aim->target);if(target.kind!=LocKind::HouseInside)throw RuleError("via door/window requires an aimed house-interior target.");game.p(actor).aim->penetrate=*route;}
                if(x.kind==ItemKind::Gun){AmmoType a;if(args.size()>=2)a=parseAmmo(args[1]);else{requireParameterDefaults(actor,"the ammunition type");if(x.loaded.empty())throw RuleError("Gun is empty.");a=x.loaded.front();}game.fireGun(actor,id,a);}else if(x.kind==ItemKind::Knife)game.fireKnife(actor,id);else throw RuleError("Only a gun or flying knife can fire.");
            }
            else if(c=="throw"){if(parts.size()>2)throw RuleError("Usage: throw [flying-knife]");if(parts.size()==1)requireParameterDefaults(actor,"the aimed flying-knife selector");int id=parts.size()==2?resolveItem(actor,parts[1],ItemKind::Knife,KnifeMode::Flying):defaultAimedWeapon(actor);game.fireKnife(actor,id);}
            else if(c=="cheat"){
                string target;
                if(parts.size()==2)target=parts[1];
                else if(parts.size()==3&&(lower(parts[1])=="move"||parts[1]=="->"))target=parts[2];
                else throw RuleError("Usage: cheat <location> | cheat move <location> | cheat -> <location>; intent is derived from the keyword.");
                game.deliberateMove(actor,resolveLocation(target));
            }
            else if(c=="marked-move"||c=="teleport"){if(parts.size()!=2)throw RuleError("Usage: ~~><location> | ~><location> | teleport <location>; no a/d argument.");game.deliberateMove(actor,resolveLocation(parts[1]));}
            else if(c=="compat"||c=="cs"){
                if(parts.size()==1){requireParameterDefaults(actor,"the compatibility step");parts.push_back(game.compatExpected());}
                if(parts.size()!=2) throw RuleError("Usage: compat small-knife|rush-home|pants|finish");
                if(lower(parts[1])=="off"){
                    game.refuseCompat(actor);
                    cout<<"OK (action right retained):\n";
                    for(size_t i=oldLog;i<game.log.size();++i) cout<<"  - "<<game.log[i]<<"\n";
                    return false;
                }
                game.compatAction(actor,parts[1]);
            }
            else if(c=="refuse"){
                game.refuseCompat(actor);
                cout<<"OK (action right retained):\n";
                for(size_t i=oldLog;i<game.log.size();++i) cout<<"  - "<<game.log[i]<<"\n";
                return false;
            }
            else if(c=="pray")throw RuleError("pray is not defined by the active Core profile; church is an ordinary location.");
            else throw RuleError("Unknown action: "+parts[0]+". Use 'help'.");
        } catch(const exception& e){game=before;cout<<"ERROR: "<<e.what()<<"\nState rolled back; action right not consumed.\n";return false;}
        cout<<"OK:\n";for(size_t i=oldLog;i<game.log.size();++i)cout<<"  - "<<game.log[i]<<"\n";
        return true;
    }

    void parseReportGlobal(string line) {
        line=canonicalPunctuation(trim(line));string compact=lower(line);
        if(compact.size()>=5&&compact.front()=='('&&compact.back()==')'&&(compact.find(':')!=string::npos||compact.find('|')!=string::npos)){
            string z=compact.substr(1,compact.size()-2);auto pos=z.find(':');if(pos==string::npos)pos=z.find('|');Game before=game;game.pointRound(parseThrow(trim(z.substr(0,pos))),parseThrow(trim(z.substr(pos+1))));undoStack.push_back(before);for(size_t i=before.log.size();i<game.log.size();++i)cout<<"  - "<<game.log[i]<<"\n";applyRestoredActionRight();return;
        }
        auto parts=split_ws(fieldSeparated(line));if(parts.empty())throw RuleError("Empty Report statement.");string c=lower(parts[0]);
        if(c.rfind("@",0)==0&&c.find("!@")!=string::npos){ // @A!@B
            auto bang=c.find("!@");string reporter=c.substr(1,bang-1);string accused=c.substr(bang+2);if(accused.find(':')!=string::npos)throw RuleError("Report intent is derived from movement syntax; omit :a/:d.");Game before=game;game.report(resolvePlayer(reporter),resolvePlayer(accused));undoStack.push_back(before);for(size_t i=before.log.size();i<game.log.size();++i)cout<<"  - "<<game.log[i]<<"\n";return;}
        if(c=="report"||c=="rep"){
            string reporter,accused;
            if(parts.size()==4&&lower(parts[2])=="on"){reporter=resolvePlayer(parts[1]);accused=resolvePlayer(parts[3]);}
            else if(c=="rep"&&parts.size()==3){reporter=resolvePlayer(parts[1]);accused=resolvePlayer(parts[2]);}
            else if(actionActor&&parts.size()==2){reporter=*actionActor;accused=resolvePlayer(parts[1]);}
            else throw RuleError("Usage: report A on B | rep A B; with a current actor: report B. Intent is derived from movement syntax.");
            Game before=game;game.report(reporter,accused);undoStack.push_back(before);for(size_t i=before.log.size();i<game.log.size();++i)cout<<"  - "<<game.log[i]<<"\n";return;
        }
        if(c=="point"||c=="rps"){if(parts.size()!=3)throw RuleError("Usage: point <reporter-throw> <accused-throw>");Game before=game;game.pointRound(parseThrow(parts[1]),parseThrow(parts[2]));undoStack.push_back(before);for(size_t i=before.log.size();i<game.log.size();++i)cout<<"  - "<<game.log[i]<<"\n";applyRestoredActionRight();return;}
        throw RuleError("Expected Report/point command.");
    }

    void applyRestoredActionRight(){
        if(!game.restoredActionRight)return;
        actionActor=*game.restoredActionRight;
        cout<<"Action right CALLBACK -> "<<*actionActor<<".\n";
        game.restoredActionRight.reset();
    }

    void run() {
        cout<<"Our Town C++ Terminal v2.1\n";
        printLanguage();
        cout<<"Type 'help'. Declared operations and game state are public.\n"<<game.publicState();
        while(!quit){
            if(auto w=game.winnerTeam();w && game.phase==Phase::Standard){cout<<"\nWINNER TEAM: "<<*w<<"\n";break;}
            try {
                if(game.reportCase.active){cout<<"town/report> ";string line;if(!getline(cin,line))break;line=canonicalPunctuation(trim(line));if(line.empty())continue;auto pt=split_ws(fieldSeparated(line));if(meta(pt))continue;parseReportGlobal(line);continue;}
                if(actionActor){string actor=*actionActor;cout<<"town/"<<actor<<"*> ";string line;if(!getline(cin,line))break;line=canonicalPunctuation(trim(line));if(line.empty())continue;auto parts=split_ws(fieldSeparated(line));if(meta(parts))continue;
                    // A typed Report is globally legal even while an action right is waiting; no availability reminder is emitted.
                    string lc=lower(parts[0]);if(lc=="report"||lc=="rep"||(lc.size()>0&&lc[0]=='@'&&lc.find("!@")!=string::npos)){parseReportGlobal(line);continue;}
                    Game before=game;bool consumed=executeAction(actor,line);if(consumed){undoStack.push_back(before);actionActor.reset();game.turn++;if(game.dogWindow.active&&game.dogWindow.owner==actor&&game.log.size()>before.log.size()){
                                // If owner had the live window but used any other successful action, it expires.
                                string last=game.log.back();if(last.find("Close-the-Door-and-Beat-the-Dog:")==string::npos){game.log.push_back("Close-the-Door-and-Beat-the-Dog window expired because the owner chose another action.");game.dogWindow.active=false;}
                            }}
                    continue;
                }
                cout<<"town/T"<<game.turn<<"> ";string line;if(!getline(cin,line))break;line=canonicalPunctuation(trim(line));if(line.empty())continue;auto parts=split_ws(fieldSeparated(line));if(meta(parts))continue;string c=lower(parts[0]);
                if(c=="report"||c=="rep"||(c.size()>0&&c[0]=='@'&&c.find("!@")!=string::npos)||c=="point"||c=="rps"||(c.front()=='('&&c.back()==')')){parseReportGlobal(line);continue;}
                // One-line winner/action syntax.
                auto arrow=line.find("->");if(arrow!=string::npos){string left=trim(line.substr(0,arrow)),right=trim(line.substr(arrow+2));auto lp=split_ws(left);string actor;if(lp.size()==1)actor=lp[0];else if(lp.size()==2&&(lower(lp[0])=="win"||lower(lp[0])=="grant"))actor=lp[1];else throw RuleError("Left side of '->' must be a player or 'win/grant <player>'.");Game beforeGrant=game;if(!grant(actor))continue;string a=*actionActor;bool consumed=executeAction(a,right);if(consumed){undoStack.push_back(beforeGrant);actionActor.reset();game.turn++;}else if(game.phase==Phase::Standard && lower(right)!="refuse"){}continue;}
                string actor;if(parts.size()==1){actor=parts[0];if(!actor.empty()&&actor[0]=='@')actor=actor.substr(1);}else if(parts.size()==2&&(c=="win"||c=="grant"||c==">>"))actor=parts[1];else if(c.rfind(">>",0)==0&&c.size()>2)actor=c.substr(2);else throw RuleError("Enter the winner as A | win A | grant A | >> A, or use 'help'.");grant(actor);
            } catch(const exception& e){cout<<"ERROR: "<<e.what()<<"\n";}
        }
        cout<<"\nFinal state:"<<game.publicState();
    }
};

static bool parseOnOff(string value,const string& field) {
    value=lower(trim(value));
    if(value=="on"||value=="yes"||value=="y"||value=="true"||value=="auto"||value=="defaults")return true;
    if(value=="off"||value=="no"||value=="n"||value=="false"||value=="explicit"||value=="strict")return false;
    throw RuleError(field+" must be on/off (aliases: auto/explicit, yes/no).");
}

static vector<PlayerSeed> parseRoster(const string& spec,double defaultHp) {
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

static void collectTerms(vector<PlayerSeed>& roster) {
    cout<<"\nFinal pre-match term (required)\n"
          <<"Civilized play: I will use the declared language in good faith, keep the game civil, and accept public rule adjudication.\n";
    for(auto& seed:roster){
        cout<<seed.name<<", type AGREE to accept; any other response means ABSENT/DQ = ";
        string answer;if(!getline(cin,answer))throw RuleError("Input ended during the required agreement step.");
        string a=lower(trim(answer));seed.termsAccepted=(a=="agree"||a=="yes"||a=="y");
        if(!seed.termsAccepted)cout<<seed.name<<" is marked ABSENT/DQ before turn 1.\n";
    }
}

static Game interactiveSetup() {
    int n,k;double defaultHp;cout<<"Number of players N = ";cin>>n;cout<<"Number of teams K = ";cin>>k;cout<<"Default HP (used when a player's HP is blank) = ";cin>>defaultHp;string dummy;getline(cin,dummy);if(n<2||k<2||k>n||defaultHp<=0)throw RuleError("Require N>=2, 2<=K<=N, default HP>0.");vector<string> teams(k);for(int i=0;i<k;++i){cout<<"Team "<<i+1<<" name = ";getline(cin,teams[i]);if(trim(teams[i]).empty())throw RuleError("Team name cannot be empty.");}
    vector<PlayerSeed> r;set<string> used;for(int i=0;i<n;++i){string name,team,hpText,defaultsText;cout<<"Player "<<i+1<<" name = ";getline(cin,name);if(name.empty()||used.count(lower(name)))throw RuleError("Player name must be unique and non-empty.");used.insert(lower(name));cout<<"Team for "<<name<<" (name or 1.."<<k<<") = ";getline(cin,team);if(!team.empty()&&all_of(team.begin(),team.end(),::isdigit)){int x=stoi(team);if(x<1||x>k)throw RuleError("Bad team index.");team=teams[x-1];}else if(find(teams.begin(),teams.end(),team)==teams.end())throw RuleError("Unknown team.");cout<<"Initial HP for "<<name<<" ["<<defaultHp<<"] = ";getline(cin,hpText);double hp=trim(hpText).empty()?defaultHp:stod(hpText);if(hp<=0)throw RuleError("Personal HP must be positive.");cout<<"Parameter defaults for "<<name<<" (on/off) = ";getline(cin,defaultsText);bool parameterDefaults=parseOnOff(defaultsText,"Parameter defaults for "+name);r.push_back({name,team,hp,{parameterDefaults},true});}
    collectTerms(r);
    return Game(r);
}

static void selfTest() {
    // 1. Open-door sprint across houses.
    {
        Game g({{"A","r"},{"B","b"}},4);
        g.phase=Phase::Standard;
        g.openDoor("A","A");
        g.openDoor("B","B");
        g.move("A",Game::inside("B"));
        if(g.p("A").location!=Game::inside("B")) throw runtime_error("door sprint failed");
    }
    // 2. Closed destination door stops ground movement at outside.
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},4);
        g.phase=Phase::Standard;
        g.openDoor("A","A");
        g.move("A",Game::inside("B"));
        if(g.p("A").location!=Game::outside("B")) throw runtime_error("closed-door stop failed");
    }
    // 3. Tower 3 is not on the house-roof plane for flying knives.
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},4);
        g.phase=Phase::Standard;

        // The ladder is bidirectional.
        g.move("A",Game::roof("A"));
        g.move("A",Game::inside("A"));

        // House ownership never restricts ladder use.
        g.openDoor("A","A");
        g.openDoor("B","B");
        g.move("A",Game::inside("B"));
        g.move("A",Game::roof("B"));

        // Roof -> outside and tower.3 -> roof are one-way jumps.
        g.move("A",Game::outside("B"));
        bool outsideToRoofRejected=false;
        try { g.move("A",Game::roof("B")); } catch(const RuleError&) { outsideToRoofRejected=true; }
        if(!outsideToRoofRejected) throw runtime_error("outside-to-roof reverse jump was accepted");

        g.p("A").location=Game::tower(3);
        g.move("A",Game::roof("B"));
        bool roofToTowerRejected=false;
        try { g.move("A",Game::tower(3)); } catch(const RuleError&) { roofToTowerRejected=true; }
        if(!roofToTowerRejected) throw runtime_error("roof-to-tower.3 reverse jump was accepted");
    }
    // 4. Tower 3 is not on the house-roof plane for flying knives.
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},4);
        g.phase=Phase::Standard;
        g.openDoor("A","A");
        g.move("A",Game::tower(1));
        g.move("A",Game::tower(2));
        g.move("A",Game::tower(3));
        int k=g.getKnife("A").id;
        g.convertKnife("A",k);
        bool rejected=false;
        try { g.aim("A",k,Game::roof("B")); } catch(const RuleError&) { rejected=true; }
        if(!rejected) throw runtime_error("tower3/roof flying-knife geometry failed");
    }
    // 5. Gun may mix normal/AP rounds and AP penetration destroys the structure.
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},4);
        g.phase=Phase::Standard;
        g.openDoor("A","A");
        g.move("A","arena");
        int gun=g.getGun("A").id;
        int b1=g.getBullet("A").id;
        int b2=g.getBullet("A").id;
        int b3=g.getBullet("A").id;
        int ap=g.combineAP("A",b1,b2).id;
        g.loadGun("A",gun,ap);
        g.loadGun("A",gun,b3);
        if(g.item(g.p("A"),gun).loaded.size()!=2) throw runtime_error("mixed chamber failed");
        g.aim("A",gun,Game::inside("B"),"door");
        g.fireGun("A",gun,AmmoType::AP);
        if(g.doors["B"]!=DoorState::Destroyed) throw runtime_error("AP breach failed");
    }
    // 6. Aim survives load but an unrelated own action cancels it.
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},4);
        g.phase=Phase::Standard;
        g.openDoor("A","A");
        g.move("A","arena");
        int gun=g.getGun("A").id;
        int bullet=g.getBullet("A").id;
        g.aim("A",gun,Game::outside("B"));
        g.loadGun("A",gun,bullet);
        if(!g.p("A").aim) throw runtime_error("aim/load persistence failed");
        g.getKnife("A");
        if(g.p("A").aim) throw runtime_error("unrelated action did not cancel aim");
    }
    // 7. Consecutive own knife acquisitions force the second knife flying.
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},4);
        g.phase=Phase::Standard;
        int k1=g.getKnife("A").id;
        g.getGun("B"); // opponent action does not break A's own-action chain
        int k2=g.getKnife("A").id;
        if(g.item(g.p("A"),k1).knifeMode!=KnifeMode::Normal || g.item(g.p("A"),k2).knifeMode!=KnifeMode::Flying)
            throw runtime_error("consecutive knife rule failed");
    }
    // 8. Raw suplex + stun-cap mechanical formula.
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},4);
        g.phase=Phase::Standard;
        g.openDoor("A","A");g.openDoor("B","B");
        g.move("A","arena");g.move("B","arena");
        g.suplex("A");
        if(g.p("B").stun!=2||g.p("B").stunCap!=3) throw runtime_error("suplex stun failed");
        g.applyStun(g.p("B"),2); // T=4>M=3 => S=3, M=2
        if(g.p("B").stun!=3||g.p("B").stunCap!=2) throw runtime_error("stun cap branch failed");
        g.applyStun(g.p("B"),1); // S>M; mechanical rule pushes S to old M=2, M=1
        if(g.p("B").stun!=2||g.p("B").stunCap!=1) throw runtime_error("S>M mechanical branch failed");
    }
    // 9. Close-the-Door-and-Beat-the-Dog trigger/effect.
    {
        Game g({{"A","r"},{"B","b"}},4);
        g.phase=Phase::Standard;
        g.openDoor("A","A");
        g.openDoor("B","B");
        g.move("B",Game::outside("A"));
        g.closeDoor("A","A");
        g.openDoor("B","A");
        if(!g.dogWindow.active) throw runtime_error("dog trigger failed");
        g.dog("A");
        if(g.p("A").location!=Game::outside("A")||g.p("B").location!=Game::inside("A")||g.doors["A"]!=DoorState::Closed)
            throw runtime_error("dog effect failed");
    }
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},4);
        g.phase=Phase::Standard;
        // C is inside A's house, but C is not its owner. B opening A's door
        // must not arm the ownership-specific reaction for C.
        g.p("A").location="arena";
        g.p("C").location=Game::inside("A");
        g.p("B").location=Game::outside("A");
        g.openDoor("B","A");
        if(g.dogWindow.active) throw runtime_error("non-owner dog trigger was accepted");
    }
    // 10. Reporter win on deliberate violation: rollback, -2.5 HP, V+1.
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},4);
        g.phase=Phase::Standard;
        g.deliberateMove("A","arena");
        g.report("B","A");
        g.pointRound(Throw::Rock,Throw::Scissors);
        if(g.p("A").location!=Game::inside("A")||fabs(g.p("A").hp-1.5)>1e-9||g.p("A").violations!=1)
            throw runtime_error("report rollback failed");
    }
    // 11. C-class accused win preserves the confirmed self-teleport special case.
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},4);
        g.phase=Phase::Standard;
        g.deliberateMove("A","arena");
        g.report("B","A");
        g.pointRound(Throw::Rock,Throw::Paper); // accused wins
        g.pointRound(Throw::Rock,Throw::Rock);  // tie
        g.pointRound(Throw::Paper,Throw::Paper);// tie -> accused wins after round 3
        if(g.p("A").location!="arena"||g.p("A").violations!=1||fabs(g.p("B").hp-3.5)>1e-9)
            throw runtime_error("C-class preservation failed");
    }
    // 12. No Report before next contest: D-class correction, rollback, V+1, no HP penalty.
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},4);
        g.phase=Phase::Standard;
        g.deliberateMove("A","arena");
        g.exOfficioIfNeeded();
        if(g.p("A").location!=Game::inside("A")||g.p("A").violations!=1||fabs(g.p("A").hp-4)>1e-9)
            throw runtime_error("D-class correction failed");
    }
    // 13. Third confirmed violation disqualifies without dropping inventory.
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},10);
        g.phase=Phase::Standard;
        g.getGun("A");
        g.addViolation(g.p("A"));g.addViolation(g.p("A"));g.addViolation(g.p("A"));
        if(g.p("A").alive||!g.p("A").disqualified||g.p("A").inventory.empty())
            throw runtime_error("third-violation DQ semantics failed");
    }
    // 14. False Report costs 0.5 HP and is not a violation.
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},4);
        g.phase=Phase::Standard;
        g.report("A","B");
        if(fabs(g.p("A").hp-3.5)>1e-9||g.p("A").violations!=0) throw runtime_error("false report failed");
    }
    // 15. Cultivation #1 creates chosen knife; #3 grants +1 HP.
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},4);
        g.phase=Phase::Standard;
        g.openDoor("A","A");g.move("A",Game::tower(1));g.move("A",Game::tower(2));g.move("A",Game::tower(3));g.pickupAll("A");
        g.cultivate("A",KnifeMode::Flying);g.cultivate("A",nullopt);g.cultivate("A",nullopt);
        if(g.p("A").cultivationCount!=3||fabs(g.p("A").hp-5)>1e-9) throw runtime_error("cultivation failed");
    }
    // 16-17. Compatibility start, refusal, and full finishing sequence.
    {
        Game g({{"A","r"},{"B","b"}},4);
        if(g.phase!=Phase::Compatibility) throw runtime_error("compat start failed");
        g.compatAction("A","knife");g.compatAction("A","rush");g.refuseCompat("A");
        if(g.phase!=Phase::Standard) throw runtime_error("compat refusal failed");
    }
    {
        Game g({{"A","r"},{"B","b"}},4);
        g.compatAction("A","knife");g.compatAction("A","rush");g.compatAction("A","pants");g.compatAction("A","finish");
        if(g.p("B").alive) throw runtime_error("compat finish failed");
    }
    // 18. Compatibility progress is joint and survives contributor changes.
    {
        Game g({{"A","r"},{"B","b"}},4);
        g.compatAction("A","knife");g.compatAction("B","rush");g.compatAction("A","pants");g.compatAction("B","finish");
        if(g.p("A").alive) throw runtime_error("cross-controller compatibility failed");
    }
    // 19. Initial/current HP are independent per-player fields.
    {
        vector<tuple<string,string,double>> roster={{"A","r",5.0},{"B","b",6.5},{"C","g",3.0}};
        Game g(roster);
        if(fabs(g.p("A").hp-5.0)>1e-9||fabs(g.p("B").hp-6.5)>1e-9||fabs(g.p("C").initialHp-3.0)>1e-9)
            throw runtime_error("personal HP initialization failed");
    }
    // 20. Compatibility proposal and object/direction variants normalize canonically.
    {
        Terminal t(Game({{"A","r"},{"B","b"}},4));
        if(t.normalizeAction("knife?").canonical()!="compat small-knife")throw runtime_error("knife? normalization failed");
        if(t.normalizeAction("B door open").canonical()!="open B")throw runtime_error("object-first door normalization failed");
    }
    // 21. Full-width punctuation and field separators are first-class syntax.
    {
        Terminal t(Game({{"A","r"},{"B","b"},{"C","g"}},4));
        if(t.normalizeAction("＞B．roof").canonical()!="move B.roof")throw runtime_error("full-width move normalization failed");
        if(t.normalizeAction("aim｜gun｜B．in｜door").canonical()!="aim gun B.in door")throw runtime_error("field separator normalization failed");
        if(t.normalizeAction("＋knife").canonical()!="get knife")throw runtime_error("full-width acquire normalization failed");
    }
    // 22. Marked movement must be genuinely illegal; ordinary illegal syntax derives accidental intent.
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},4);g.phase=Phase::Standard;
        bool markedLegalRejected=false;try{g.deliberateMove("A",Game::roof("A"));}catch(const RuleError&){markedLegalRejected=true;}
        if(!markedLegalRejected||g.p("A").location!=Game::inside("A"))throw runtime_error("legal marked-move rejection failed");
        g.ordinaryMove("A",Game::roof("B"));
        if(!g.pendingViolation.active||g.pendingViolation.intent!=Intent::Accidental||g.p("A").location!=Game::roof("B"))throw runtime_error("accidental movement derivation failed");
        auto cb=g.exOfficioIfNeeded();
        if(!cb||!cb->restoreOriginalActionRight||g.p("A").location!=Game::inside("A")||g.p("A").violations!=1)throw runtime_error("accidental callback failed");
    }
    // 23. Deliberate CALLBACK rolls back but never restores the spent action right.
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},4);g.phase=Phase::Standard;g.deliberateMove("A","arena");auto cb=g.exOfficioIfNeeded();
        if(!cb||cb->restoreOriginalActionRight||g.p("A").location!=Game::inside("A")||g.p("A").violations!=1)throw runtime_error("deliberate callback failed");
    }
    // 24. Normal door-line fire stops at the nearest occupied layer; AP hits every layer.
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},5);g.phase=Phase::Standard;g.p("A").location="arena";g.p("B").location=Game::outside("C");
        int gun=g.getGun("A").id;int normal=g.getBullet("A").id;int n1=g.getBullet("A").id;int n2=g.getBullet("A").id;int ap=g.combineAP("A",n1,n2).id;g.loadGun("A",gun,normal);g.loadGun("A",gun,ap);
        g.aim("A",gun,Game::inside("C"),"door");g.fireGun("A",gun,AmmoType::Normal);
        if(fabs(g.p("B").hp-4)>1e-9||fabs(g.p("C").hp-5)>1e-9||g.doors["C"]==DoorState::Destroyed)throw runtime_error("normal nearest door layer failed");
        g.aim("A",gun,Game::inside("C"),"door");g.fireGun("A",gun,AmmoType::AP);
        if(fabs(g.p("B").hp-3)>1e-9||fabs(g.p("C").hp-4)>1e-9||g.doors["C"]!=DoorState::Destroyed)throw runtime_error("AP ordered door penetration failed");
        int x1=g.getBullet("A").id,x2=g.getBullet("A").id;int ap2=g.combineAP("A",x1,x2).id;g.loadGun("A",gun,ap2);g.aim("A",gun,Game::inside("C"),"door");g.fireGun("A",gun,AmmoType::AP);
        if(fabs(g.p("B").hp-2)>1e-9||fabs(g.p("C").hp-3)>1e-9)throw runtime_error("AP destroyed-door line failed");
    }
    // 25. Window-line normal fire destroys only the intact window; AP crosses the destroyed window and hits inside.
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},5);g.phase=Phase::Standard;g.p("A").location="arena";
        int gun=g.getGun("A").id;int normal=g.getBullet("A").id;int n1=g.getBullet("A").id;int n2=g.getBullet("A").id;int ap=g.combineAP("A",n1,n2).id;g.loadGun("A",gun,normal);g.loadGun("A",gun,ap);
        g.aim("A",gun,Game::inside("B"),"window");g.fireGun("A",gun,AmmoType::Normal);
        if(g.windows["B"]!=WindowState::Destroyed||fabs(g.p("B").hp-5)>1e-9)throw runtime_error("normal window stop failed");
        g.aim("A",gun,Game::inside("B"),"window");g.fireGun("A",gun,AmmoType::AP);
        if(fabs(g.p("B").hp-4)>1e-9)throw runtime_error("AP destroyed-window line failed");
    }
    // 26. Direct structure shooting is rejected; structures are only entities inside declared lines.
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},4);g.phase=Phase::Standard;int gun=g.getGun("A").id;bool rejected=false;try{g.aimStructure("A",gun,"B","door");}catch(const RuleError&){rejected=true;}if(!rejected)throw runtime_error("direct structure fire was accepted");
    }
    // 27. Per-player defaults and pre-match absence are independent player fields.
    {
        vector<PlayerSeed> seeds={{"A","r",4,{false},true},{"B","b",4,{true},false},{"C","g",4,{true},true}};Game g(seeds);
        if(g.p("A").language.parameterDefaults||!g.p("B").absent||g.p("B").alive||!g.p("B").disqualified)throw runtime_error("player language/terms fields failed");
        Terminal t(g);ostringstream captured;streambuf* old=cout.rdbuf(captured.rdbuf());bool omitted=t.executeAction("A","get");bool explicitAction=t.executeAction("A","get knife");cout.rdbuf(old);if(omitted)throw runtime_error("disabled defaults accepted omission");if(!explicitAction)throw runtime_error("explicit parameter rejected with defaults off");
    }
    cout<<"ALL SELF-TESTS PASSED (27 rule groups)\n";
}

} // namespace ot

int main(int argc,char** argv){
    using namespace ot;
    try {
        string playersSpec;double hp=4;bool test=false,agreeAll=false;
        for(int i=1;i<argc;++i){string a=argv[i];if(a=="--players"&&i+1<argc)playersSpec=argv[++i];else if(a=="--hp"&&i+1<argc)hp=stod(argv[++i]);else if(a=="--agree-all")agreeAll=true;else if(a=="--self-test")test=true;else if(a=="--help"){cout<<"Usage: ./our_town [--players A:red[:HP[:auto|explicit]],B:blue[:HP[:auto|explicit]]] [--hp DEFAULT] [--agree-all] [--self-test]\n";return 0;}else throw RuleError("Unknown CLI option: "+a);}
        if(test){selfTest();return 0;}
        Game g;
        if(playersSpec.empty())g=interactiveSetup();else{auto roster=parseRoster(playersSpec,hp);if(!agreeAll)collectTerms(roster);g=Game(roster);}
        Terminal(std::move(g)).run();
    } catch(const exception& e){cerr<<"Fatal: "<<e.what()<<"\n";return 1;}
    return 0;
}
