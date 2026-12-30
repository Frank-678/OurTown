#include "ot/game.h"
namespace ot {

vector<PlayerSeed> Game::uniformRoster(const vector<pair<string,string>>& roster,double hp){vector<PlayerSeed> out;for(const auto& [name,team]:roster)out.push_back({name,team,hp,{},true});return out;}

vector<PlayerSeed> Game::seededRoster(const vector<tuple<string,string,double>>& roster){vector<PlayerSeed> out;for(const auto& [name,team,hp]:roster)out.push_back({name,team,hp,{},true});return out;}

Game::Game(const vector<PlayerSeed>& roster){
        for (const auto& seed:roster) addHouse(seed.name);
        addTower();
        for (string k: {"arena","church"}) {
            locations[k] = Location{k,LocKind::Open,1,"",0,k};
            ground[k] = {};
        }
        for (const auto& seed:roster) {
            if(!isfinite(seed.hp)||seed.hp<=0)throw RuleError("Every player's initial HP must be positive.");
            Player p; p.name=seed.name; p.team=seed.team; p.hp=seed.hp; p.initialHp=seed.hp; p.location=inside(seed.name);
            p.language=seed.language;p.termsAccepted=seed.termsAccepted;p.termsAdminOverride=seed.termsAdminOverride;
            if(!seed.termsAccepted&&!seed.termsAdminOverride){p.alive=false;p.disqualified=true;p.absent=true;}
            players[seed.name]=p;
            if(!seed.termsAccepted){
                log.push_back(seed.termsAdminOverride
                    ? "Administrator waived pre-match ABSENT/DQ after "+seed.name+" declined the civilized-play term."
                    : "Pre-match ABSENT/DQ for "+seed.name+" after term non-acceptance.");
            }
        }
        ground[tower(3)].push_back(makeItem(ItemKind::Wand));
        int present=0;for(const auto& [_,q]:players)if(q.alive)present++;
        if (roster.size()==2&&present==2) phase=Phase::Compatibility;
    }

Game::Game(const vector<tuple<string,string,double>>& roster):Game(seededRoster(roster)){}

Game::Game(const vector<pair<string,string>>& roster,double hp):Game(uniformRoster(roster,hp)){}

WorldSnapshot Game::worldSnapshot() const{
        return {doors,windows,players,ground,nextItemId,phase,compat,dogWindow,flyWindow,peaceUntil,rainUntil};
    }

void Game::restoreWorld(const WorldSnapshot& s){
        doors=s.doors;windows=s.windows;players=s.players;ground=s.ground;
        nextItemId=s.nextItemId;phase=s.phase;compat=s.compat;dogWindow=s.dogWindow;flyWindow=s.flyWindow;
        peaceUntil=s.peaceUntil;rainUntil=s.rainUntil;
    }

string Game::inside(const string& h){return h+":inside";}

string Game::roof(const string& h){return h+":roof";}

string Game::outside(const string& h){return h+":outside";}

string Game::tower(int f){return f==1?"tower:1:inside":"tower:"+to_string(f);}

string Game::towerOutside(){return "tower:1:outside";}

Item Game::makeItem(ItemKind k){
        Item x; x.id=nextItemId++; x.kind=k;
        if (k==ItemKind::Knife) x.knifeMode=KnifeMode::Normal;
        if (k==ItemKind::Bullet) x.ammoType=AmmoType::Normal;
        return x;
    }

Player& Game::p(const string& n){
        auto it=players.find(n); if(it==players.end()) throw RuleError("Unknown player: "+n); return it->second;
    }

const Player& Game::p(const string& n) const{
        auto it=players.find(n); if(it==players.end()) throw RuleError("Unknown player: "+n); return it->second;
    }

const Location& Game::loc(const string& k) const{
        auto it=locations.find(k); if(it==locations.end()) throw RuleError("Unknown location: "+k); return it->second;
    }

vector<string> Game::playerNames() const{ vector<string> v; for(auto& kv:players)v.push_back(kv.first); return v; }

void Game::addHouse(const string& h){
        string proj="house:"+h;
        locations[inside(h)] = Location{inside(h),LocKind::HouseInside,1,h,0,proj};
        locations[roof(h)] = Location{roof(h),LocKind::HouseRoof,2,h,0,proj};
        locations[outside(h)] = Location{outside(h),LocKind::HouseOutside,1,h,0,"outside:"+h};
        doors[h]=DoorState::Closed; windows[h]=WindowState::Intact;
        ground[inside(h)]={}; ground[roof(h)]={}; ground[outside(h)]={};
    }

void Game::addTower(){
        const string in=tower(1),out=towerOutside();
        locations[in]=Location{in,LocKind::TowerInside,1,"",1,"tower"};
        locations[out]=Location{out,LocKind::TowerOutside,1,"",1,"tower:outside"};
        ground[in]={};ground[out]={};
        for(int f=2;f<=3;++f){string k=tower(f);locations[k]=Location{k,LocKind::Tower,f,"",f,"tower"};ground[k]={};}
}

void Game::requireAlive(Player& q){
        if (!q.alive) throw RuleError(q.name + (q.absent?" is absent/disqualified.":q.disqualified?" is disqualified.":" is dead."));
    }

void Game::requireAwake(Player& q){ if(q.stun>0) throw RuleError(q.name+" has S="+to_string(q.stun)+"; this action right can only be used to wake."); }

void Game::breakAimUnlessCompatible(Player& q, const string& action){
        if (!q.aim) return;
        if (action=="aim" || (action=="load" && q.aim->weaponKind==ItemKind::Gun) || action=="fire") return;
        q.aim.reset();
        log.push_back(q.name+"'s Aim was cancelled by incompatible action ["+action+"].");
    }

Player& Game::beginAction(const string& name, const string& action, bool allowStunned){
        Player& q=p(name); requireAlive(q); if(!allowStunned) requireAwake(q); breakAimUnlessCompatible(q,action); return q;
    }

void Game::expireReactions(const string& actor){
    if(dogWindow.active&&dogWindow.owner==actor)dogWindow={};
    if(flyWindow.active&&flyWindow.owner==actor)flyWindow={};
}

void Game::finishAction(Player& q, const string& action){
    // Dog itself creates the next Fly opportunity. All other spent actions
    // end the current owner's opportunity, regardless of the input syntax.
    if(action!="dog")expireReactions(q.name);
    if(action!="pray"&&action!="kneel")q.prayer=0;
    q.knifeRun=action=="get_knife"?min(2,q.knifeRun+1):0;
    q.lastOwnAction=action;
    checkDeath(q);
}

void Game::checkDeath(Player& q){
        if(q.alive && q.hp<=0) {
            q.alive=false; q.aim.reset();
            auto& pile=ground[q.location]; pile.insert(pile.end(),q.inventory.begin(),q.inventory.end());
            vector<string> labels; for(auto& x:q.inventory) labels.push_back(x.label()); q.inventory.clear();
            log.push_back(q.name+" died naturally at "+q.location+"; dropped ["+join(labels,", ")+"].");
        }
    }

void Game::disqualifyIfThird(Player& q){
        if(q.violations>=3 && q.alive) {
            q.alive=false; q.disqualified=true; q.aim.reset();
            log.push_back(q.name+" reached V=3 and is immediately disqualified. Inventory remains attached to the disqualified public player record and is not dropped.");
        }
    }

void Game::addViolation(Player& q){
        q.violations++;
        log.push_back(q.name+" confirmed violation count -> V="+to_string(q.violations)+".");
    }

Item& Game::item(Player& q, int id){
        for(auto& x:q.inventory) if(x.id==id) return x;
        throw RuleError(q.name+" does not carry item #"+to_string(id)+".");
    }

const Item& Game::item(const Player& q, int id) const{
        for(auto& x:q.inventory) if(x.id==id) return x;
        throw RuleError(q.name+" does not carry item #"+to_string(id)+".");
    }

void Game::eraseItem(Player& q, int id){
        auto it=find_if(q.inventory.begin(),q.inventory.end(),[&](auto& x){return x.id==id;});
        if(it==q.inventory.end()) throw RuleError("Item not found.");
        q.inventory.erase(it);
    }

vector<string> Game::damagePositions(const string& attacker,const vector<string>& targets,double damage){
        set<string> targetSet(targets.begin(),targets.end());
        vector<string> victims;
        for(auto& [n,q]:players) if(q.alive && targetSet.count(q.location) && n!=attacker) {
            q.hp -= damage; victims.push_back(n);
            ostringstream o; o<<n<<" took "<<damage<<" position damage -> HP="<<q.hp<<"."; log.push_back(o.str());
            checkDeath(q);
        }
        return victims;
    }

vector<string> Game::damagePosition(const string& attacker,const string& target,double damage){return damagePositions(attacker,{target},damage);}

bool Game::hasDamageablePlayersAt(const string& attacker,const string& target) const{for(const auto& [n,q]:players)if(q.alive&&n!=attacker&&q.location==target)return true;return false;}

void Game::applyStun(Player& q, int d){
        if(q.stunCap==0){log.push_back(q.name+" has M=0 and is immune to new stun.");return;}
        int oldM=q.stunCap, T=q.stun+d;
        if(T<oldM) q.stun=T;
        else { q.stun=oldM; q.stunCap=max(0,oldM-1); }
        log.push_back(q.name+" receives +"+to_string(d)+" stun -> S="+to_string(q.stun)+", M="+to_string(q.stunCap)+".");
    }

} // namespace ot
