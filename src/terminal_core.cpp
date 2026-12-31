#include "ot/terminal.h"
namespace ot {

Terminal::Terminal(Game g,optional<string> initialActor,shared_ptr<ExtensionRegistry> extensionRegistry,optional<UserSession> authenticatedUser):game(std::move(g)),operationAudit(game.log.matchId()),actionActor(std::move(initialActor)),extensions(std::move(extensionRegistry)),userSession(std::move(authenticatedUser)){
        if(!extensions)extensions=make_shared<ExtensionRegistry>();
        if(actionActor&&(!game.players.count(*actionActor)||!game.p(*actionActor).alive))throw RuleError("Scenario action-right holder must be a living declared player.");
    }

const Game& Terminal::inspectGame() const{return game;}

optional<string> Terminal::currentActionActor() const{return actionActor;}

bool Terminal::isMeta(const string& c){string x=lower(c);return x=="help"||x=="?"||x==":help"||x=="check"||x.rfind("check(",0)==0||x=="query"||x=="inspect"||x=="state"||x=="status"||x==":state"||x=="map"||x=="locations"||x=="log"||x==":log"||x=="history"||x=="items"||x=="me"||x=="undo"||x==":undo"||x=="language"||x=="lang"||x=="syntax"||x=="grammar"||x=="symbols"||x=="defaults"||x=="rules"||x=="quit"||x=="exit"||x==":quit";}

bool Terminal::isViolationVerb(const string& c){
        static const set<string> verbs={
            "move","open","close","lock",
            "get","convert","combine","load","drop","symbolic-drop","pickup","steal","symbolic-steal",
            "kneel","pray","cultivate","knife","self","suplex","pull","wake",
            "aim","aimdoor","aimwindow","fire","throw"
        };
        return verbs.count(lower(c));
    }

bool Terminal::isViolationTolerantVerb(const string& verb) const{return isViolationVerb(verb)||(extensions&&extensions->violationTolerant(verb));}

const shared_ptr<ExtensionRegistry>& Terminal::extensionRegistry() const{return extensions;}

bool Terminal::isAdministratorReviewRequest(const vector<string>& parts){
        if(parts.empty()||lower(parts[0])!="admin")return false;
        return parts.size()==1||(parts.size()==2&&(lower(parts[1])=="review"||lower(parts[1])=="inspect"));
    }

void Terminal::openAdministratorReview(){
        if(!verifyAdministratorPasswordInteractive(cin,cout,"administrator review"))throw RuleError("Administrator authentication failed.");
        administratorReviewOpen=true;
        cout<<"Administrator review opened. Use state | log [N] | audit | query ... | resume.\n";
    }

void Terminal::printAdministratorReviewHelp() const{
        cout<<"Administrator review commands:\n"
              "  state                 complete current public match state\n"
              "  log [N]               last N cold game events\n"
              "  audit                 full operation and event audit\n"
              "  query state|map|log   structured read-only queries\n"
              "  resume                return to the interrupted prompt\n";
    }

void Terminal::printUserHistory(int n) const{
        if(!userSession)throw RuleError("No authenticated user session; configure OUR_TOWN_USER_NAME and OUR_TOWN_USER_PASSWORD first.");
        filesystem::path directory=userSession->historyRoot/userSession->username;
        error_code ec;if(!filesystem::exists(directory,ec)){cout<<"No saved history for "<<userSession->username<<".\n";return;}
        vector<filesystem::directory_entry> entries;
        for(const auto& entry:filesystem::directory_iterator(directory,ec))if(entry.is_regular_file()&&entry.path().extension()==".jsonl")entries.push_back(entry);
        if(ec)throw RuleError("Cannot read user history: "+ec.message());
        sort(entries.begin(),entries.end(),[](const auto& a,const auto& b){return a.last_write_time()>b.last_write_time();});
        cout<<"Saved history for "<<userSession->username<<":\n";
        for(int i=0;i<static_cast<int>(entries.size())&&i<n;++i)cout<<"  "<<entries[i].path().filename().string()<<"\n";
        if(entries.empty())cout<<"  (none)\n";
    }

filesystem::path Terminal::saveUserHistory() const{
        if(!userSession)throw RuleError("No authenticated user session.");
        filesystem::path directory=userSession->historyRoot/userSession->username;
        return saveAuditLog(directory/("match_"+game.log.matchId()+".jsonl"));
    }

bool Terminal::grant(const string& actor){
        game.log.setTurn(game.turn);
        string a=resolvePlayer(actor);
        // A provisional hit can make the next winner appear dead. Check the
        // corrected world before consuming the pending case.
        if(!game.eligibleBeforeCorrection(a))throw RuleError(a+" cannot receive an action right because they are not alive.");
        const auto& pending=game.pendingViolation;
        if(pending.active&&pending.intent==Intent::Deliberate&&pending.canKeep&&!game.p(a).alive)
            throw RuleError(a+" cannot receive an action right because they are not alive.");
        size_t callbackLog=game.log.size();
        auto callback=game.exOfficioIfNeeded();
        if(callback){
            cout<<"CALLBACK:\n";
            for(size_t i=callbackLog;i<game.log.size();++i)if(game.log.isPublic(i))cout<<"  - "<<game.log[i]<<"\n";
            cout<<"CALLBACK forced skip -> "<<callback->accused<<". Submitted next-contest winner "<<a<<" remains applied.\n";
        }
        if(!game.p(a).alive) throw RuleError(a+" became ineligible during ex-officio correction and cannot receive this action right.");
        if(game.flyWindow.active && game.flyWindow.owner!=a){
            game.flyWindow={};
        }
        if(game.dogWindow.active && game.dogWindow.owner!=a) {
            game.dogWindow.active=false;
        }
        actionActor=a;cout<<"Action right -> "<<a<<".\n";return true;
    }

void Terminal::resolveAdministratorDqReview(string line){
        string decision=lower(trim(canonicalPunctuation(line)));
        DqReviewDecision choice;
        if(decision=="confirm"||decision=="dq")choice=DqReviewDecision::Confirm;
        else if(decision=="keep"||decision=="continue")choice=DqReviewDecision::KeepPriorStep;
        else if(decision=="retry"||decision=="reenter"||decision=="re-enter")choice=DqReviewDecision::RetryPriorStep;
        else throw CommandError("Administrator DQ choice must be confirm, keep, or retry.");
        if(!verifyAdministratorPasswordInteractive(cin,cout,"DQ decision"))throw RuleError("Administrator authentication failed; DQ review remains pending.");
        DqReviewResult result=game.resolvePendingDqReview(choice);
        if(choice==DqReviewDecision::Confirm){
            cout<<"Administrator confirmed DQ for "<<result.player<<".\n";
            lastActionOutcome="administrator_confirmed_dq";
            lastActionDetail="Triggering operation rolled back; V=3 and DQ confirmed.";
            return;
        }
        if(choice==DqReviewDecision::KeepPriorStep){
            cout<<"Administrator declined DQ; the triggering operation remains valid.\n";
            lastActionOutcome="administrator_declined_dq_keep_prior_step";
            lastActionDetail="Triggering operation kept; player remains V=2.";
            return;
        }
        if(!undoStack.empty())undoStack.pop_back();
        game.turn=result.triggeringTurn;
        actionActor=result.player;
        cout<<"Administrator declined DQ; the triggering operation was invalidated. Action right -> "<<result.player<<" for re-entry.\n";
        lastActionOutcome="administrator_declined_dq_retry_prior_step";
        lastActionDetail="Triggering operation rolled back; action right restored for re-entry; player remains V=2.";
    }

} // namespace ot
