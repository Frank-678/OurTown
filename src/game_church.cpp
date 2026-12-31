#include "ot/game.h"
namespace ot {

bool Game::highGround(const string& at) const{
    return loc(at).kind==LocKind::HouseRoof||at==tower(3);
}

void Game::kneel(const string& name){
    Player& q=beginAction(name,"kneel");
    if(q.location!="church")throw RuleError("Kneel at church.");
    q.prayer=1;
    finishAction(q,"kneel");
    log.push_back(name+" kneels at church.");
}

void Game::pray(const string& name,const string& effect){
    Player& q=beginAction(name,"pray");
    if(q.location!="church"||q.prayer==0)throw RuleError("Kneel at church before praying.");
    if(q.prayer<3&&!effect.empty())throw RuleError("Only the third prayer casts an effect.");
    if(q.prayer==3&&effect.empty())throw CommandError("Choose peace or rain on the third prayer.");
    applyPrayer(q,effect);
}

// Called after legal validation or by the provisional action interpreter.
// Deadlines are ordinary turn numbers, so Report/RPS never ages a spell.
void Game::applyPrayer(Player& q,const string& effect){
    constexpr int peaceTurns=15,rainTurns=10;
    if(effect.empty()){
        q.prayer=min(3,q.prayer+1);
        log.push_back(q.name+" advances prayer.");
    }else if(effect=="peace"){
        peaceUntil=turn+peaceTurns;
        for(auto& [house,door]:doors)
            if(door!=DoorState::Destroyed)door=DoorState::Open;
        dogWindow={};
        q.prayer=0;
        log.push_back(q.name+" casts peace. Doors open. No closing, locking or picking up until turn "+to_string(peaceUntil)+" inclusive.");
    }else if(effect=="rain"){
        rainUntil=turn+rainTurns;
        for(auto& [id,other]:players){
            if(!other.alive||!highGround(other.location))continue;
            const auto& node=loc(other.location);
            other.location=node.kind==LocKind::HouseRoof?inside(node.house):tower(2);
            log.push_back(id+" descends safely to "+other.location+".");
        }
        q.prayer=0;
        log.push_back(q.name+" casts rain. Highest levels unavailable through turn "+to_string(rainUntil)+".");
    }else throw CommandError("Expected peace or rain.");
    finishAction(q,"pray");
}

} // namespace ot
