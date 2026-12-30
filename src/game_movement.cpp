#include "ot/game.h"
namespace ot {

bool Game::groundAccessible(const Location& a,const Location& b) const{
        if(a.z!=1||b.z!=1) return false;
        if(a.kind==LocKind::TowerInside||b.kind==LocKind::TowerInside)
            return (a.kind==LocKind::TowerInside&&b.kind==LocKind::TowerOutside)||
                   (a.kind==LocKind::TowerOutside&&b.kind==LocKind::TowerInside);
        if(a.kind==LocKind::HouseInside){auto s=doors.at(a.house);if(s!=DoorState::Open&&s!=DoorState::Destroyed)return false;}
        if(b.kind==LocKind::HouseInside){auto s=doors.at(b.house);if(s!=DoorState::Open&&s!=DoorState::Destroyed)return false;}
        return true;
    }

bool Game::canMove(const string& a,const string& b) const{
        if(a==b||(rainActive()&&highGround(b))) return false;
        const auto& s=loc(a);
        const auto& d=loc(b);
        if(groundAccessible(s,d))return true;
        if(s.kind==LocKind::TowerInside&&d.kind==LocKind::Tower&&d.towerFloor==2)return true;
        if(s.kind==LocKind::Tower&&s.towerFloor==2&&d.kind==LocKind::TowerInside)return true;
        if(s.kind==LocKind::Tower&&d.kind==LocKind::Tower)return abs(s.towerFloor-d.towerFloor)==1;
        if(((s.kind==LocKind::HouseInside&&d.kind==LocKind::HouseRoof)||
            (s.kind==LocKind::HouseRoof&&d.kind==LocKind::HouseInside))&&
           s.house==d.house)return true;
        return false;
    }

bool Game::canJump(const string& a,const string& b) const{
        if(a==b||(rainActive()&&highGround(b)))return false;
        const auto& s=loc(a);const auto& d=loc(b);
        if(s.kind==LocKind::Tower&&s.towerFloor==2&&d.kind==LocKind::TowerOutside)return true;
        if(s.kind==LocKind::HouseRoof&&d.kind==LocKind::HouseOutside&&s.house==d.house)return true;
        if(s.kind==LocKind::Tower&&s.towerFloor==3&&d.kind==LocKind::HouseRoof)return true;
        return s.kind==LocKind::Tower&&s.towerFloor==3&&d.kind==LocKind::TowerInside&&d.towerFloor==1;
    }

void Game::requireNearDoor(const Player& q,const string& h) const{
        if(!doors.count(h)) throw RuleError("Unknown house: "+h);
        if(q.location!=inside(h)&&q.location!=outside(h)) throw RuleError(q.name+" is not at the inside/outside side of "+h+".door.");
    }

void Game::openDoor(const string& name,const string& h){
        Player& q=beginAction(name,"open"); requireNearDoor(q,h);
        auto& d=doors[h]; if(d==DoorState::Destroyed)throw RuleError("The door no longer exists."); if(d==DoorState::Open)throw RuleError("The door is already open.");
        bool locked=(d==DoorState::Locked);
        if(locked && q.location!=inside(h)) throw RuleError("A locked door cannot be opened from outside.");
        d=DoorState::Open;
        log.push_back(name+(locked?" unlocks and opens ":" opens ")+h+".door.");
        // Dog trigger: owner inside own house, a different player opens from outside, regardless of team.
        if(name!=h && players.count(h) && players[h].alive && players[h].location==inside(h) && q.location==outside(h)) {
            dogWindow={true,h,name,h,turn};
        }
        finishAction(q,"open");
    }

void Game::closeDoor(const string& name,const string& h){Player& q=beginAction(name,"close");if(peaceActive())throw RuleError("Peace keeps all doors open.");requireNearDoor(q,h);if(doors[h]!=DoorState::Open)throw RuleError("Only an open door can be closed.");doors[h]=DoorState::Closed;log.push_back(name+" closes "+h+".door.");finishAction(q,"close");}

void Game::lockDoor(const string& name,const string& h){Player& q=beginAction(name,"lock");if(peaceActive())throw RuleError("Peace keeps all doors open.");requireNearDoor(q,h);if(doors[h]!=DoorState::Closed)throw RuleError("Only a closed door can be locked.");doors[h]=DoorState::Locked;log.push_back(name+" locks "+h+".door.");finishAction(q,"lock");}

// A walk can be legal even when the requested interior is not reachable.
optional<string> Game::walkDestination(const string& src,const string& dst) const{
    if(canMove(src,dst))return dst;
    const auto& d=loc(dst);
    if(d.kind==LocKind::HouseInside && canMove(src,outside(d.house))){
        const auto door=doors.at(d.house);
        if(door==DoorState::Closed||door==DoorState::Locked)return outside(d.house);
    }
    return nullopt;
}

void Game::moveImpl(const string& name,const string& dst,optional<Intent> violationIntent){
    Player& q=p(name);
    requireAlive(q);
    const string src=q.location;
    if(canJump(src,dst)){
        if(src==tower(3)&&dst==tower(1))throw CommandError("tower.3 -> tower.1.in is a jump-only edge; use 'jump t1.in' (or legacy 'jump31').");
        throw CommandError("This is a jump-only edge; use 'jump <location>', not move/mv.");
    }
    requireAwake(q);
    const auto landing=walkDestination(src,dst);
    if(violationIntent==Intent::Deliberate&&(src==dst||landing))
        throw MarkedLegalError("A marked move must be illegal and change position.");
    if(!landing&&!violationIntent)throw RuleError("Illegal one-step move: "+src+" -> "+dst+".");
    // Capture Aim, lastOwnAction and hidden reactions BEFORE beginAction.
    auto snapshot=landing?nullptr:make_shared<WorldSnapshot>(worldSnapshot());
    beginAction(name,"move");
    q.location=landing.value_or(dst);
    const string arrow=violationIntent==Intent::Deliberate?" ~~> ":" -> ";
    log.push_back(name+": "+src+arrow+q.location+(q.location==dst?".":" (destination door stops entry)."));
    finishAction(q,"move");
    if(!landing)recordPositionViolation(name,*violationIntent,"move "+dst,src,dst,std::move(snapshot));
}

void Game::move(const string& name,const string& dst){moveImpl(name,dst,nullopt);}

void Game::ordinaryMove(const string& name,const string& dst){moveImpl(name,dst,Intent::Accidental);}

void Game::deliberateMove(const string& name,const string& dst){moveImpl(name,dst,Intent::Deliberate);}

void Game::jump(const string& name,const string& dst){
        Player& q=beginAction(name,"jump");string src=q.location;
        if(canMove(src,dst))throw CommandError("This is an ordinary movement edge; use 'move <location>', not jump.");
        if(!canJump(src,dst))throw CommandError("No defined jump edge connects "+src+" to "+dst+".");
        q.location=dst;
        if(src==tower(3)&&dst==tower(1)){q.hp-=1;log.push_back(name+" jumps tower.3 -> tower.1.in and loses 1 HP.");}
        else log.push_back(name+" jumps "+src+" -> "+dst+".");
        finishAction(q,"jump");
    }

void Game::jump31(const string& name){
        if(p(name).location!=tower(3))throw CommandError("jump31 is only available from tower.3; use 'jump <location>' for ordinary jump edges.");
        jump(name,tower(1));
    }

void Game::wake(const string& name){Player& q=beginAction(name,"wake",true);if(q.stun<=0)throw RuleError("No stun to wake from.");q.stun--;finishAction(q,"wake");log.push_back(name+" wakes once -> S="+to_string(q.stun)+", M="+to_string(q.stunCap)+".");}

} // namespace ot
