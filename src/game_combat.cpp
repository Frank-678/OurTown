#include "ot/game.h"
namespace ot {

void Game::knifeAttack(const string& name,int id){Player& q=beginAction(name,"knife");Item& k=item(q,id);if(k.kind!=ItemKind::Knife||k.knifeMode!=KnifeMode::Normal)throw RuleError("Ordinary melee requires a normal-state knife.");auto victims=damagePosition(name,q.location,1);log.push_back(name+" knife-attacks position "+q.location+"; hit ["+join(victims,", ")+"].");finishAction(q,"knife");}

void Game::selfAttack(const string& name,int id){Player& q=beginAction(name,"self");Item& k=item(q,id);if(k.kind!=ItemKind::Knife||k.knifeMode!=KnifeMode::Normal)throw RuleError("Self-attack requires a normal-state knife.");q.hp-=1;log.push_back(name+" self-attacks for exactly 1 HP.");finishAction(q,"self");}

void Game::suplex(const string& name){Player& q=beginAction(name,"suplex");if(!q.raw())throw RuleError("Suplex is Raw-only.");vector<Player*> targets;for(auto& [n,t]:players)if(t.alive&&n!=name&&t.location==q.location)targets.push_back(&t);if(targets.empty())throw RuleError("No other living player is co-located.");log.push_back(name+" uses Raw suplex at "+q.location+".");for(auto* t:targets)applyStun(*t,2);finishAction(q,"suplex");}

void Game::pullDown(const string& name,const string& target){Player& q=beginAction(name,"pull");Player& t=p(target);requireAlive(t);const auto& lo=loc(q.location);const auto& up=loc(t.location);if(up.z!=lo.z+1||up.projection!=lo.projection)throw RuleError("Pull-down requires exact vertical correspondence, one floor apart.");string old=t.location;t.location=q.location;applyStun(t,1);log.push_back(name+" pulls "+target+" down from "+old+" to "+q.location+".");finishAction(q,"pull");}

void Game::dog(const string& name){Player& q=beginAction(name,"dog");if(!dogWindow.active||dogWindow.owner!=name)throw RuleError("No live Close-the-Door-and-Beat-the-Dog reaction belongs to this player.");string h=dogWindow.house,intr=dogWindow.intruder;if(name!=h)throw RuleError("Only the owner of this house may initiate Close-the-Door-and-Beat-the-Dog.");if(doors[h]==DoorState::Destroyed)throw RuleError("Destroyed door cannot support this reaction.");if(q.location!=inside(h)||p(intr).location!=outside(h))throw RuleError("The house owner must be the inside party and the intruder must be outside.");q.location=outside(h);p(intr).location=inside(h);doors[h]=DoorState::Closed;dogWindow.active=false;log.push_back(name+" uses Close-the-Door-and-Beat-the-Dog: owner -> outside, "+intr+" -> inside, door -> closed (not locked).");finishAction(q,"dog");}

} // namespace ot
