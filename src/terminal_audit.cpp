#include "ot/terminal.h"
namespace ot {

string Terminal::auditStateFingerprint() const{
        ostringstream state;
        state<<game.publicState()<<"action_actor="<<(actionActor?*actionActor:"none")<<'\n';
        state<<"pending_violation="<<(game.pendingViolation.active?"yes":"no")
             <<";accused="<<game.pendingViolation.accused
             <<";intent="<<intentName(game.pendingViolation.intent)
             <<";operation="<<game.pendingViolation.operation<<'\n';
        state<<"pending_dq_review="<<(game.pendingDqReview.active?"yes":"no")
             <<";player="<<game.pendingDqReview.player
             <<";operation="<<game.pendingDqReview.violation.operation<<'\n';
        state<<"internal_dog_window="<<(game.dogWindow.active?"yes":"no")<<";owner="<<game.dogWindow.owner
             <<";internal_fly_window="<<(game.flyWindow.active?"yes":"no")<<";owner="<<game.flyWindow.owner<<'\n';
        if(extensions)for(const auto& extension:extensions->ordered()){auto metadata=extension->metadata();state<<"extension="<<lower(metadata.id)<<'@'<<metadata.version<<";api="<<metadata.apiVersion<<";priority="<<metadata.priority<<'\n';}
        return fingerprintText(state.str());
    }

Terminal::ActiveInputAudit Terminal::beginAuditedInput(const string& prompt,const string& actor,const string& raw){
        string normalized=canonicalPunctuation(trim(raw));
        return {operationAudit.begin(game.turn,prompt,actor,raw,normalized,auditStateFingerprint()),game.log.size()};
    }

void Terminal::completeAuditedInput(const ActiveInputAudit& active,const string& classification,const string& outcome,const string& detail,bool consumed){
        vector<string> eventIds;
        const auto& events=game.log.entries();
        for(size_t i=active.eventStart;i<events.size();++i)eventIds.push_back(events[i].eventId);
        operationAudit.complete(active.index,classification,outcome,detail,consumed,auditStateFingerprint(),eventIds);
    }

const vector<AuditOperation>& Terminal::inspectOperations() const{return operationAudit.operations();}

void Terminal::showCompleteAuditLog() const{
        cout<<"\n=== COMPLETE AUDIT LOG | match_id="<<game.log.matchId()<<" | operations="<<operationAudit.size()<<" | events="<<game.log.size()<<" ===\n";
        for(const auto& op:operationAudit.operations()){
            cout<<'['<<op.receivedAtUtc<<" .. "<<op.completedAtUtc<<"]"
                <<" [operation_id="<<op.operationId<<"] [turn_id=TURN-"<<setw(6)<<setfill('0')<<op.turn<<setfill(' ')
                <<"] [prompt="<<op.promptContext<<"] [actor="<<(op.actor.empty()?"none":op.actor)<<"]"
                <<" raw=\""<<op.rawInput<<"\" normalized=\""<<op.normalizedInput<<"\""
                <<" outcome="<<op.outcome<<" consumed="<<(op.actionRightConsumed?"true":"false")
                <<" state="<<op.beforeStateFingerprint<<"->"<<op.afterStateFingerprint;
            if(!op.detail.empty())cout<<" detail=\""<<op.detail<<"\"";
            if(!op.relatedEventIds.empty())cout<<" events=["<<join(op.relatedEventIds,",")<<']';
            cout<<'\n';
        }
        cout<<"--- COMMITTED GAME EVENTS ---\n";
        for(size_t i=0;i<game.log.size();++i)cout<<game.log[i]<<"\n";
        cout<<"=== END AUDIT LOG ===\n";
    }

filesystem::path Terminal::saveAuditLog(filesystem::path target) const{
        string filename="our_town_"+game.log.matchId()+".jsonl";
        if(target.empty())target=filename;
        error_code ec;if(filesystem::exists(target,ec)&&filesystem::is_directory(target,ec))target/=filename;
        if(!target.parent_path().empty())filesystem::create_directories(target.parent_path(),ec);
        ofstream out(target);if(!out)throw runtime_error("Cannot open audit-log destination: "+target.string());
        map<string,string> teamIds,playerIds;int teamIndex=1,playerIndex=1;
        for(const auto& [name,p]:game.players){
            if(!teamIds.count(p.team)){ostringstream id;id<<game.log.matchId()<<"-TEAM-"<<setw(4)<<setfill('0')<<teamIndex++;teamIds[p.team]=id.str();}
            ostringstream id;id<<game.log.matchId()<<"-PLAYER-"<<setw(4)<<setfill('0')<<playerIndex++;playerIds[name]=id.str();
        }
        out<<"{\"record_type\":\"match_manifest\",\"schema\":\"our-town-audit/2.0\",\"match_id\":\""<<jsonEscape(game.log.matchId())<<"\",\"exported_at_utc\":\""<<utcTimestampNow()<<"\",\"final_turn_id\":\"TURN-"<<setw(6)<<setfill('0')<<game.turn<<"\",\"operation_count\":"<<operationAudit.size()<<",\"event_count\":"<<game.log.size()<<",\"extensions\":[";
        bool firstExtension=true;if(extensions)for(const auto& extension:extensions->ordered()){auto metadata=extension->metadata();if(!firstExtension)out<<',';firstExtension=false;out<<"{\"id\":\""<<jsonEscape(lower(metadata.id))<<"\",\"name\":\""<<jsonEscape(metadata.name)<<"\",\"version\":\""<<jsonEscape(metadata.version)<<"\",\"api_version\":"<<metadata.apiVersion<<",\"priority\":"<<metadata.priority<<'}';}out<<"],\"players\":[";
        bool first=true;for(const auto& [name,p]:game.players){if(!first)out<<',';first=false;string status=p.alive?"alive":p.absent?"absent_dq":p.disqualified?"dq":"dead";out<<"{\"player_id\":\""<<playerIds[name]<<"\",\"name\":\""<<jsonEscape(name)<<"\",\"team_id\":\""<<teamIds[p.team]<<"\",\"team_name\":\""<<jsonEscape(p.team)<<"\",\"status\":\""<<status<<"\",\"hp\":"<<p.hp<<",\"violations\":"<<p.violations<<'}';}out<<"]}\n";
        for(const auto& op:operationAudit.operations()){
            out<<"{\"record_type\":\"operation\",\"schema\":\"our-town-audit/2.0\",\"match_id\":\""<<jsonEscape(game.log.matchId())<<"\",\"operation_id\":\""<<op.operationId<<"\",\"sequence\":"<<op.sequence<<",\"received_at_utc\":\""<<op.receivedAtUtc<<"\",\"completed_at_utc\":\""<<op.completedAtUtc<<"\",\"turn_id\":\"TURN-"<<setw(6)<<setfill('0')<<op.turn<<"\",\"prompt_context\":\""<<jsonEscape(op.promptContext)<<"\",\"actor_player_id\":";
            if(op.actor.empty()||!playerIds.count(op.actor))out<<"null";else out<<'"'<<playerIds[op.actor]<<'"';
            out<<",\"actor_name\":"<<(op.actor.empty()?"null":"\""+jsonEscape(op.actor)+"\"")<<",\"raw_input\":\""<<jsonEscape(op.rawInput)<<"\",\"normalized_input\":\""<<jsonEscape(op.normalizedInput)<<"\",\"classification\":\""<<jsonEscape(op.classification)<<"\",\"outcome\":\""<<jsonEscape(op.outcome)<<"\",\"detail\":\""<<jsonEscape(op.detail)<<"\",\"action_right_consumed\":"<<(op.actionRightConsumed?"true":"false")<<",\"state_changed\":"<<(op.beforeStateFingerprint!=op.afterStateFingerprint?"true":"false")<<",\"before_state_fingerprint\":\""<<op.beforeStateFingerprint<<"\",\"after_state_fingerprint\":\""<<op.afterStateFingerprint<<"\",\"related_event_ids\":[";
            for(size_t i=0;i<op.relatedEventIds.size();++i){if(i)out<<',';out<<'"'<<op.relatedEventIds[i]<<'"';}out<<"]}\n";
        }
        for(const auto& e:game.log.entries())out<<"{\"record_type\":\"event\",\"schema\":\"our-town-audit/2.0\",\"match_id\":\""<<jsonEscape(game.log.matchId())<<"\",\"event_id\":\""<<jsonEscape(e.eventId)<<"\",\"sequence\":"<<e.sequence<<",\"timestamp_utc\":\""<<e.timestampUtc<<"\",\"turn_id\":\"TURN-"<<setw(6)<<setfill('0')<<e.turn<<"\",\"visibility\":\""<<(e.publicVisible?"public":"internal")<<"\",\"message\":\""<<jsonEscape(e.message)<<"\"}\n";
        out<<"{\"record_type\":\"final_state\",\"schema\":\"our-town-audit/2.0\",\"match_id\":\""<<jsonEscape(game.log.matchId())<<"\",\"state_fingerprint\":\""<<auditStateFingerprint()<<"\",\"public_state\":\""<<jsonEscape(game.publicState())<<"\"}\n";
        out.close();if(!out)throw runtime_error("Failed while writing audit log: "+target.string());return filesystem::absolute(target);
    }

void Terminal::offerEndLogActions(){
        cout<<"\nEnd-of-match audit log: [1] show  [2] save  [3] show+save  [4] neither\nChoice [4] = ";
        string choice;if(!getline(cin,choice))return;auto choiceAudit=beginAuditedInput("end/log-choice","",choice);string normalizedChoice=lower(trim(choice));bool show=normalizedChoice=="1"||normalizedChoice=="show"||normalizedChoice=="3"||normalizedChoice=="both";bool save=normalizedChoice=="2"||normalizedChoice=="save"||normalizedChoice=="3"||normalizedChoice=="both";
        completeAuditedInput(choiceAudit,"end_log_choice",show&&save?"show_and_save":show?"show":save?"save":"neither","",false);
        if(show)showCompleteAuditLog();
        if(save){cout<<"Save file or directory [./our_town_"<<game.log.matchId()<<".jsonl] = ";string path;if(!getline(cin,path))return;auto pathAudit=beginAuditedInput("end/log-path","",path);completeAuditedInput(pathAudit,"end_log_path","accepted_save_target",trim(path),false);try{auto saved=saveAuditLog(trim(path));cout<<"Audit log saved: "<<saved.string()<<"\n";}catch(const exception& e){cout<<"ERROR: "<<e.what()<<"\n";}}
    }

} // namespace ot
