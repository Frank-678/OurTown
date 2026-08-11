#include "ot/game.h"
namespace ot {

bool Game::remoteGeometry(ItemKind k,const Location& s,const Location& d) const{
        if(s.key==d.key)return false;
        if(k==ItemKind::Knife)return s.z==d.z&&s.projection!=d.projection;
        if(k==ItemKind::Gun)return s.projection!=d.projection;
        return false;
    }

bool Game::houseEntryPath(const Location& dst, ItemKind k, const string& pen) const{
        string h=dst.house;
        if(pen=="door"||pen=="window") return k==ItemKind::Gun;
        if(doors.at(h)==DoorState::Open||doors.at(h)==DoorState::Destroyed)return true;
        if(windows.at(h)==WindowState::Destroyed)return true;
        return false;
    }

void Game::aim(const string& name,int wid,const string& target,const string& pen){
        Player& q=beginAction(name,"aim");Item& w=item(q,wid);const auto& s=loc(q.location);const auto& d=loc(target);
        if(w.kind==ItemKind::Knife){if(w.knifeMode!=KnifeMode::Flying)throw RuleError("Only a flying-state knife can Aim remotely.");}
        else if(w.kind!=ItemKind::Gun)throw RuleError("Only guns or flying knives can Aim.");
        if(!s.remoteAllowed())throw RuleError("Remote weapons cannot be used from inside a house.");
        if(!remoteGeometry(w.kind,s,d))throw RuleError("Remote geometry is not legal for this weapon.");
        if(d.kind==LocKind::HouseInside){if(w.kind==ItemKind::Knife&&!houseEntryPath(d,w.kind,pen))throw RuleError("Intact door/window blocks this flying-knife line.");if(w.kind==ItemKind::Gun&&!pen.empty()&&!houseEntryPath(d,w.kind,pen))throw RuleError("Invalid gun trajectory.");}
        else if(!pen.empty()) throw RuleError("via door/window is only valid when aiming at a house interior.");
        q.aim=Aim{w.kind,w.id,target,pen};log.push_back(name+" aims "+w.label()+" at "+target+(pen.empty()?"":" via "+pen)+".");finishAction(q,"aim");
    }

void Game::aimStructure(const string&,int,const string&,const string&){throw RuleError("Direct shooter -> door/window fire is forbidden. Aim at X.inside via door/window so the ordered entity line is explicit.");}

void Game::consumeAmmo(Item& g,AmmoType a){auto it=find(g.loaded.begin(),g.loaded.end(),a);if(it==g.loaded.end())throw RuleError("Selected ammunition is not loaded.");g.loaded.erase(it);}

void Game::fireGun(const string& name,int gid,AmmoType ammo){Player& q=beginAction(name,"fire");Item& g=item(q,gid);if(g.kind!=ItemKind::Gun)throw RuleError("Selected item is not a gun.");if(!q.aim||q.aim->weaponId!=gid)throw RuleError("This gun has no valid Aim.");if(find(g.loaded.begin(),g.loaded.end(),ammo)==g.loaded.end())throw RuleError("Selected ammunition is not loaded.");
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

void Game::fireKnife(const string& name,int kid){Player& q=beginAction(name,"fire");Item k=item(q,kid);if(k.kind!=ItemKind::Knife||k.knifeMode!=KnifeMode::Flying)throw RuleError("Selected item is not a flying-state knife.");if(!q.aim||q.aim->weaponId!=kid)throw RuleError("This flying knife has no valid Aim.");const auto& s=loc(q.location);const auto& d=loc(q.aim->target);if(!s.remoteAllowed()||!remoteGeometry(ItemKind::Knife,s,d))throw RuleError("Flying-knife geometry is no longer legal.");if(d.kind==LocKind::HouseInside&&!houseEntryPath(d,ItemKind::Knife,""))throw RuleError("Intact door/window blocks the flying knife.");auto victims=damagePosition(name,d.key,1);eraseItem(q,kid);ground[d.key].push_back(k);q.aim.reset();log.push_back(name+" throws "+k.label()+" at "+d.key+"; hit ["+join(victims,", ")+"]. Knife lands there.");finishAction(q,"fire");}

} // namespace ot
