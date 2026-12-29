#include "ot/terminal.h"
namespace ot {

optional<string> Terminal::checkPayload(const string& line){
        string cleaned=trim(canonicalPunctuation(line));string folded=lower(cleaned);
        if(folded.rfind("check(",0)==0){
            if(cleaned.size()<7||cleaned.back()!=')')throw CommandError("Usage: check(<action>) or check(<player> -> <action>).");
            return trim(cleaned.substr(6,cleaned.size()-7));
        }
        if(folded=="check")throw CommandError("Usage: check(<action>) or check(<player> -> <action>).");
        if(folded.rfind("check ",0)==0)return trim(cleaned.substr(6));
        return nullopt;
    }

Terminal::CheckResult Terminal::runCheck(const string& expression,optional<string> contextualActor) const{
        string actor,action=trim(expression);auto arrow=action.find("->");
        if(arrow!=string::npos){
            string left=trim(action.substr(0,arrow));action=trim(action.substr(arrow+2));auto words=split_ws(left);
            if(words.size()==1)actor=resolvePlayer(words[0]);
            else if(words.size()==2&&(lower(words[0])=="win"||lower(words[0])=="grant"))actor=resolvePlayer(words[1]);
            else throw CommandError("check actor must be '<player> ->' or 'win <player> ->'.");
        }else{
            if(!contextualActor)throw CommandError("No current action-right holder. Use check(<player> -> <action>).");
            actor=*contextualActor;
        }
        if(action.empty())throw CommandError("check requires an actor action.");
        auto words=split_ws(fieldSeparated(action));
        if(words.empty()||isMeta(words[0])||checkPayload(action))throw CommandError("check accepts one actor action, not a shell/meta command.");

        Game basis=game;
        if(!contextualActor&&basis.pendingViolation.active)basis.exOfficioIfNeeded();
        Terminal probe(std::move(basis),actor,extensions);ActionCommand parsed;
        try{parsed=probe.normalizeAction(action);}catch(const exception& e){ostringstream detail;detail<<"actor="<<actor<<"; action="<<action<<"; INVALID; not a violation; severity=none; "<<e.what();cout<<"CHECK: "<<detail.str()<<"\n";return {"invalid",detail.str()};}
        ostringstream suppressed;streambuf* prior=cout.rdbuf(suppressed.rdbuf());bool consumed=false;
        try{consumed=probe.executeAction(actor,action);cout.rdbuf(prior);}catch(...){cout.rdbuf(prior);throw;}
        const string& result=probe.lastActionOutcome;
        ostringstream detail;detail<<"actor="<<actor<<"; action="<<action<<"; ";
        if(result=="accepted"||result=="accepted_action_right_retained"){
            detail<<"LEGAL; severity=0; predicted_action_right_consumed="<<(consumed?"true":"false")<<'.';
            cout<<"CHECK: "<<detail.str()<<"\n";return {"legal",detail.str()};
        }
        if(result=="automatic_third_strike_dq"){
            detail<<"VIOLATION; intent="<<intentName(parsed.deliberate?Intent::Deliberate:Intent::Accidental)<<"; severity=3 critical; V=2 -> V=3 immediate DQ; all provisional effects roll back; Report/RPS bypassed.";
            cout<<"CHECK: "<<detail.str()<<"\n";return {"violation_severity_3",detail.str()};
        }
        if(result=="pending_third_strike_dq_review"){
            detail<<"VIOLATION; intent="<<intentName(parsed.deliberate?Intent::Deliberate:Intent::Accidental)<<"; severity=3 critical; V=2 third-strike candidate; administrator review is required before DQ, rollback, or V increment.";
            cout<<"CHECK: "<<detail.str()<<"\n";return {"violation_severity_3_admin_review",detail.str()};
        }
        if(result.rfind("provisional_",0)==0&&probe.game.pendingViolation.active){
            const auto& v=probe.game.pendingViolation;int severity=2;string effect="all state effects are provisional and fully rollback on Report/CALLBACK";
            if(!v.effectApplied){severity=1;effect="no deterministic state effect";}
            else if(v.type=="self_teleport"){severity=1;effect="self-position only; it may survive only if the accused wins C-class";}
            detail<<"VIOLATION; intent="<<intentName(v.intent)<<"; severity="<<severity<<"; "<<effect<<'.';
            cout<<"CHECK: "<<detail.str()<<"\n";return {"violation_severity_"+to_string(severity),detail.str()};
        }
        detail<<(result=="rejected_marked_legal"?"REJECTED; severity=0; deliberate marker targets an otherwise legal action.":"INVALID; not a violation; severity=none; "+probe.lastActionDetail);
        cout<<"CHECK: "<<detail.str()<<"\n";return {result=="rejected_marked_legal"?"rejected_marked_legal":"invalid",detail.str()};
    }

} // namespace ot
