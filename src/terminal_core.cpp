#include "ot/terminal.h"
namespace ot {

Terminal::Terminal(Game g,optional<string> initialActor,shared_ptr<ExtensionRegistry> extensionRegistry):game(std::move(g)),operationAudit(game.log.matchId()),actionActor(std::move(initialActor)),extensions(std::move(extensionRegistry)){
        if(!extensions)extensions=make_shared<ExtensionRegistry>();
        if(actionActor&&(!game.players.count(*actionActor)||!game.p(*actionActor).alive))throw RuleError("Scenario action-right holder must be a living declared player.");
    }

const Game& Terminal::inspectGame() const{return game;}

optional<string> Terminal::currentActionActor() const{return actionActor;}

bool Terminal::isMeta(const string& c){string x=lower(c);return x=="help"||x=="?"||x==":help"||x=="check"||x.rfind("check(",0)==0||x=="state"||x=="status"||x==":state"||x=="map"||x=="locations"||x=="log"||x==":log"||x=="items"||x=="me"||x=="undo"||x==":undo"||x=="language"||x=="lang"||x=="syntax"||x=="grammar"||x=="symbols"||x=="defaults"||x=="rules"||x=="quit"||x=="exit"||x==":quit";}

bool Terminal::isViolationVerb(const string& c){
        static const set<string> verbs={
            "move","jump31","open","close","lock","dog",
            "get","convert","combine","load","drop","symbolic-drop","pickup","steal","symbolic-steal",
            "cultivate","knife","self","suplex","pull","wake",
            "aim","aimdoor","aimwindow","fire","throw"
        };
        return verbs.count(lower(c));
    }

bool Terminal::isViolationTolerantVerb(const string& verb) const{return isViolationVerb(verb)||(extensions&&extensions->violationTolerant(verb));}

const shared_ptr<ExtensionRegistry>& Terminal::extensionRegistry() const{return extensions;}

bool Terminal::grant(const string& actor){
        game.log.setTurn(game.turn);
        string a=resolvePlayer(actor);if(!game.p(a).alive)throw RuleError(a+" cannot receive an action right because they are not alive.");
        size_t callbackLog=game.log.size();
        auto callback=game.exOfficioIfNeeded();
        if(callback){
            cout<<"CALLBACK:\n";
            for(size_t i=callbackLog;i<game.log.size();++i)cout<<"  - "<<game.log[i]<<"\n";
            cout<<"CALLBACK forced skip -> "<<callback->accused<<". Submitted next-contest winner "<<a<<" remains applied.\n";
        }
        if(!game.p(a).alive) throw RuleError(a+" became ineligible during ex-officio correction and cannot receive this action right.");
        if(game.dogWindow.active && game.dogWindow.owner!=a) {
            game.log.push_back("Close-the-Door-and-Beat-the-Dog window expired because the next contest was won by "+a+".");game.dogWindow.active=false;
        }
        actionActor=a;cout<<"Action right -> "<<a<<".";if(game.p(a).stun>0)cout<<"  S="<<game.p(a).stun<<": wake only.";if(game.dogWindow.active&&game.dogWindow.owner==a)cout<<"  Dog reaction is available now.";cout<<"\n";return true;
    }

void Terminal::applyRestoredActionRight(){
        if(!game.restoredActionRight)return;
        actionActor=*game.restoredActionRight;
        cout<<"Action right CALLBACK -> "<<*actionActor<<".\n";
        game.restoredActionRight.reset();
    }

} // namespace ot
