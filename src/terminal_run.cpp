#include "ot/terminal.h"
namespace ot {

void Terminal::spendRight(const Game& before,const Game& undoState,const string& actor){
    undoStack.push_back(undoState);
    actionActor.reset();
    ++game.turn;
    if(before.dogWindow.active&&before.dogWindow.owner==actor)game.dogWindow={};
    if(before.flyWindow.active&&before.flyWindow.owner==actor)game.flyWindow={};
}

void Terminal::run(){
        cout<<"Our Town C++ Terminal v"<<OT_VERSION_STRING<<"\n";
        printLanguage();
        cout<<"Type 'help'. Before a winner is submitted, no player's parameter defaults are active.\n"
            <<"Declared operations and game state are public.\n"<<game.publicState();
        optional<string> concludedWinner;
        while(!quit){
            if(administratorReviewOpen){
                string prompt="town/admin/review";cout<<prompt<<"> ";string raw;if(!getline(cin,raw))break;
                auto activeAudit=beginAuditedInput(prompt,"",raw);string line=canonicalPunctuation(trim(raw));
                try{
                    if(line.empty()){completeAuditedInput(activeAudit,"administrator_review","empty_input","",false);continue;}
                    auto parts=split_ws(fieldSeparated(line));if(parts.empty())throw CommandError("Empty command.");string command=lower(parts[0]);
                    if(command=="resume"||command=="return"||command=="back"){administratorReviewOpen=false;cout<<"Administrator review closed.\n";completeAuditedInput(activeAudit,"administrator_review","resumed","",false);continue;}
                    if(command=="help"||command=="?"){printAdministratorReviewHelp();completeAuditedInput(activeAudit,"administrator_review","help","",false);continue;}
                    if(command=="state"){cout<<game.publicState();completeAuditedInput(activeAudit,"administrator_review","state","",false);continue;}
                    if(command=="log"){int count=20;if(parts.size()==2)count=stoi(parts[1]);else if(parts.size()!=1)throw CommandError("Usage: log [N].");printLog(count);completeAuditedInput(activeAudit,"administrator_review","log","",false);continue;}
                    if(command=="audit"||command=="full-log"){showCompleteAuditLog();completeAuditedInput(activeAudit,"administrator_review","full_audit","",false);continue;}
                    if(command=="history"){int count=20;if(parts.size()==2)count=stoi(parts[1]);else if(parts.size()!=1)throw CommandError("Usage: history [N].");printUserHistory(count);completeAuditedInput(activeAudit,"administrator_review","history","",false);continue;}
                    if(command=="query"||command=="inspect"){printQuery(parts);completeAuditedInput(activeAudit,"administrator_review","query","",false);continue;}
                    throw CommandError("Administrator review accepts state, log [N], audit, query, history [N], help, or resume.");
                }catch(const exception& e){completeAuditedInput(activeAudit,"administrator_review","error",e.what(),false);cout<<"ERROR: "<<e.what()<<"\n";}
                continue;
            }
            if(game.pendingDqReview.active){
                const auto& review=game.pendingDqReview;
                string prompt="town/admin/dq";cout<<prompt<<"> ";string raw;if(!getline(cin,raw))break;
                auto activeAudit=beginAuditedInput(prompt,"",raw);string line=canonicalPunctuation(trim(raw));
                try{
                    if(line.empty()){completeAuditedInput(activeAudit,"administrator_dq_review","empty_input","",false);continue;}
                    auto parts=split_ws(fieldSeparated(line));
                    if(!parts.empty()&&(lower(parts[0])=="query"||lower(parts[0])=="inspect")){
                        printQuery(parts);completeAuditedInput(activeAudit,"administrator_dq_query","accepted","",false);continue;
                    }
                    if(!parts.empty()&&lower(parts[0])=="state"){
                        cout<<game.publicState();completeAuditedInput(activeAudit,"administrator_dq_review","state","",false);continue;
                    }
                    if(!parts.empty()&&lower(parts[0])=="log"){
                        int count=20;if(parts.size()==2)count=stoi(parts[1]);else if(parts.size()!=1)throw CommandError("Usage: log [N].");printLog(count);completeAuditedInput(activeAudit,"administrator_dq_review","log","",false);continue;
                    }
                    if(!parts.empty()&&(lower(parts[0])=="audit"||lower(parts[0])=="full-log")){
                        showCompleteAuditLog();completeAuditedInput(activeAudit,"administrator_dq_review","full_audit","",false);continue;
                    }
                    if(!parts.empty()&&(lower(parts[0])=="help"||parts[0]=="?")){
                        cout<<"Administrator DQ review for "<<review.player<<": confirm | keep | retry. Read-only: state | log [N] | audit | query ...\n";
                        completeAuditedInput(activeAudit,"administrator_dq_review","help","",false);continue;
                    }
                    resolveAdministratorDqReview(line);
                    completeAuditedInput(activeAudit,"administrator_dq_review",lastActionOutcome,lastActionDetail,false);
                }catch(const exception& e){completeAuditedInput(activeAudit,"administrator_dq_review","error",e.what(),false);cout<<"ERROR: "<<e.what()<<"\n";}
                continue;
            }
            if(actionActor&&!game.p(*actionActor).alive)actionActor.reset();
            if(auto w=game.winnerTeam();w&&!game.pendingViolation.active&&!game.reportCase.active){concludedWinner=*w;cout<<"\nWINNER TEAM: "<<*w<<"\n";break;}
            optional<ActiveInputAudit> activeAudit;
            try {
                if(game.reportCase.active){
                    string prompt=game.reportCase.offering?"town/report [claim PLAYER | pass]":game.reportCase.intent==Intent::Accidental?"town/report [admit | contest]":"town/report [point | forfeit]";cout<<prompt<<"> ";string raw;if(!getline(cin,raw))break;activeAudit=beginAuditedInput(prompt,"",raw);string line=canonicalPunctuation(trim(raw));
                    if(line.empty()){completeAuditedInput(*activeAudit,"empty_input","noop","",false);activeAudit.reset();continue;}
                    if(auto expression=checkPayload(line)){auto checked=runCheck(*expression,nullopt);completeAuditedInput(*activeAudit,"check",checked.outcome,checked.detail,false);activeAudit.reset();continue;}
                    auto pt=split_ws(fieldSeparated(line));if(isAdministratorReviewRequest(pt)){openAdministratorReview();completeAuditedInput(*activeAudit,"administrator_review","opened","",false);activeAudit.reset();continue;}if(meta(pt)){completeAuditedInput(*activeAudit,"meta","accepted","",false);activeAudit.reset();continue;}
                    parseReportGlobal(line);completeAuditedInput(*activeAudit,"report_control","accepted","",false);activeAudit.reset();continue;
                }
                if(actionActor){
                    string actor=*actionActor;string prompt="town/"+actor+":"+(game.p(actor).language.parameterDefaults?"auto":"explicit");cout<<prompt<<"*> ";string raw;if(!getline(cin,raw))break;activeAudit=beginAuditedInput(prompt,actor,raw);string line=canonicalPunctuation(trim(raw));
                    if(line.empty()){completeAuditedInput(*activeAudit,"empty_input","noop","",false);activeAudit.reset();continue;}
                    if(auto expression=checkPayload(line)){auto checked=runCheck(*expression,actor);completeAuditedInput(*activeAudit,"check",checked.outcome,checked.detail,false);activeAudit.reset();continue;}
                    auto parts=split_ws(fieldSeparated(line));if(parts.empty())throw CommandError("Empty command.");if(isAdministratorReviewRequest(parts)){openAdministratorReview();completeAuditedInput(*activeAudit,"administrator_review","opened","",false);activeAudit.reset();continue;}if(meta(parts)){completeAuditedInput(*activeAudit,"meta","accepted","",false);activeAudit.reset();continue;}
                    // A typed Report is globally legal even while an action right is waiting; no availability reminder is emitted.
                    string lc=lower(parts[0]);if(lc=="report"||lc=="rep"||(lc.size()>0&&lc[0]=='@'&&lc.find("!@")!=string::npos)){parseReportGlobal(line);completeAuditedInput(*activeAudit,"report_control","accepted","",false);activeAudit.reset();continue;}
                    Game before=game;bool consumed=executeAction(actor,line);if(consumed)spendRight(before,before,actor);
                    completeAuditedInput(*activeAudit,"actor_action",lastActionOutcome,lastActionDetail,consumed);activeAudit.reset();
                    continue;
                }
                string prompt="town/T"+to_string(game.turn)+"/winner";cout<<prompt<<"> ";string raw;if(!getline(cin,raw))break;activeAudit=beginAuditedInput(prompt,"",raw);string line=canonicalPunctuation(trim(raw));
                if(line.empty()){completeAuditedInput(*activeAudit,"empty_input","noop","",false);activeAudit.reset();continue;}
                if(auto expression=checkPayload(line)){auto checked=runCheck(*expression,nullopt);completeAuditedInput(*activeAudit,"check",checked.outcome,checked.detail,false);activeAudit.reset();continue;}
                auto parts=split_ws(fieldSeparated(line));if(parts.empty())throw CommandError("Empty command.");if(isAdministratorReviewRequest(parts)){openAdministratorReview();completeAuditedInput(*activeAudit,"administrator_review","opened","",false);activeAudit.reset();continue;}if(meta(parts)){completeAuditedInput(*activeAudit,"meta","accepted","",false);activeAudit.reset();continue;}string c=lower(parts[0]);
                if(c=="report"||c=="rep"||(c.size()>0&&c[0]=='@'&&c.find("!@")!=string::npos)||c=="point"||c=="rps"||(c.front()=='('&&c.back()==')')){parseReportGlobal(line);completeAuditedInput(*activeAudit,"report_control","accepted","",false);activeAudit.reset();continue;}
                // One-line winner/action syntax.
                auto arrow=line.find("->");if(arrow!=string::npos){string left=trim(line.substr(0,arrow)),right=trim(line.substr(arrow+2));auto lp=split_ws(left);string actor;if(lp.size()==1)actor=lp[0];else if(lp.size()==2&&(lower(lp[0])=="win"||lower(lp[0])=="grant"))actor=lp[1];else throw RuleError("Left side of '->' must be a player or 'win/grant <player>'.");Game beforeGrant=game;if(!grant(actor)){completeAuditedInput(*activeAudit,"winner_and_action","winner_rejected","",false);activeAudit.reset();continue;}string a=*actionActor;Game beforeAction=game;bool consumed=executeAction(a,right);if(consumed)spendRight(beforeAction,beforeGrant,a);completeAuditedInput(*activeAudit,"winner_and_action",lastActionOutcome,lastActionDetail,consumed);activeAudit.reset();continue;}
                string actor;if(parts.size()==1){actor=parts[0];if(!actor.empty()&&actor[0]=='@')actor=actor.substr(1);}else if(parts.size()==2&&(c=="win"||c=="grant"||c==">>"))actor=parts[1];else if(c.rfind(">>",0)==0&&c.size()>2)actor=c.substr(2);else throw RuleError("Enter the winner as A | win A | grant A | >> A, or use 'help'.");grant(actor);completeAuditedInput(*activeAudit,"winner_submission","accepted","action_right_holder="+resolvePlayer(actor),false);activeAudit.reset();
            } catch(const exception& e){if(activeAudit){completeAuditedInput(*activeAudit,"input","error",e.what(),false);activeAudit.reset();}cout<<"ERROR: "<<e.what()<<"\n";}
        }
        cout<<"\nFinal state:"<<game.publicState();
        if(concludedWinner){game.log.setTurn(game.turn);game.log.push_back("MATCH ENDED: winner_team="+*concludedWinner+".");offerEndLogActions();}
        if(userSession){
            try{cout<<"User history saved: "<<saveUserHistory().string()<<"\n";}
            catch(const exception& e){cout<<"ERROR: user history was not saved: "<<e.what()<<"\n";}
        }
    }

} // namespace ot
