#include "ot/game.h"
namespace ot {

optional<string> Game::winnerTeam() const{set<string> aliveTeams;for(auto& [n,q]:players)if(q.alive)aliveTeams.insert(q.team);if(aliveTeams.size()==1)return *aliveTeams.begin();return nullopt;}

string Game::aimText(const Player& q) const{if(!q.aim)return "none";ostringstream o;o<<q.aim->target<<"/weapon#"<<q.aim->weaponId;if(!q.aim->penetrate.empty())o<<" via "<<q.aim->penetrate;return o.str();}

string Game::publicState() const{
        ostringstream o;o<<"\n=== OUR TOWN | turn "<<turn<<" | phase "<<(phase==Phase::Compatibility?"compatibility":"standard")<<" ===\n";
        for(auto& [n,q]:players){o<<left<<setw(10)<<n<<" team="<<setw(10)<<q.team<<" "<<(q.alive?"ALIVE":q.absent?"ABSENT/DQ":q.disqualified?"DQ":"DEAD")<<" HP="<<q.hp<<"/"<<q.initialHp<<" loc="<<q.location<<" S="<<q.stun<<" M="<<q.stunCap<<" V="<<q.violations<<" defaults="<<(q.language.parameterDefaults?"on":"off")<<" Raw="<<(q.raw()?"yes":"no")<<" knife-run="<<q.knifeRun<<" prayer="<<q.prayer<<" cult="<<q.cultivationCount<<" Aim="<<aimText(q)<<" inv=[";for(size_t i=0;i<q.inventory.size();++i){if(i)o<<", ";o<<q.inventory[i].label();}o<<"]\n";}
        if(peaceActive())o<<"peace-remaining="<<peaceUntil-turn+1<<"\n";
        if(rainActive())o<<"rain-remaining="<<rainUntil-turn+1<<"\n";
        o<<"-- structures --\n";for(auto& [h,d]:doors)o<<h<<": door="<<doorName(d)<<" window="<<windowName(windows.at(h))<<"\n";
        o<<"-- ground items --\n";bool any=false;for(auto& [k,v]:ground)if(!v.empty()){any=true;o<<k<<": [";for(size_t i=0;i<v.size();++i){if(i)o<<", ";o<<v[i].label();}o<<"]\n";}if(!any)o<<"none\n";
        if(reportCase.active)o<<"report-case: reporter="<<reportCase.reporter<<" accused="<<reportCase.accused<<" response="<<(reportCase.offering?"claim|pass":reportCase.intent==Intent::Accidental?"admit|contest":"point|forfeit")<<" rounds="<<reportCase.rounds<<" death-mode="<<(reportCase.deathMode?"yes":"no")<<"\n";
        return o.str();
    }

} // namespace ot
