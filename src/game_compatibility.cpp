#include "ot/game.h"
namespace ot {

string Game::compatExpected() const{ static vector<string> s={"small-knife","rush-home","pants","finish"};return s.at(compat.step); }

void Game::compatAction(const string& actor,const string& token){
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

void Game::refuseCompat(const string& actor){if(phase!=Phase::Compatibility)throw RuleError("Compatibility phase is not active.");phase=Phase::Standard;compat={};log.push_back(actor+" refuses compatibility: prior classic progress is voided; Standard play begins and the same won action right is retained.");}

} // namespace ot
