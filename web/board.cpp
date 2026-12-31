// A single local game per tab/process. Both the WebAssembly and stdio hosts
// use this adapter. All rule checks and provisional effects belong to Core/OTL.
#include "ot/terminal.h"
#include "ot/setup.h"

namespace ot {
namespace {
string quoteJson(const string& value){return "\""+jsonEscape(value)+"\"";}
string itemsJson(const vector<Item>& items){
    vector<string> out;
    for(const auto& item:items)out.push_back(quoteJson(item.label()));
    return "["+join(out,",")+"]";
}
string boardState(const Terminal& t){
    const Game& g=t.inspectGame();
    ostringstream out;
    out<<boolalpha<<setprecision(15);
    out<<"{\"turn\":"<<g.turn<<",\"actor\":"<<quoteJson(t.currentActionActor().value_or(""))
       <<",\"peace\":"<<max(0,g.peaceUntil-g.turn+1)<<",\"rain\":"<<max(0,g.rainUntil-g.turn+1)
       <<",\"classic\":"<<(g.phase==Phase::Compatibility?g.compat.step:-1)
       <<",\"winner\":"<<quoteJson(g.pendingViolation.active||g.reportCase.active?"":g.winnerTeam().value_or(""))
       <<",\"players\":[";
    bool first=true;
    for(const auto& [id,p]:g.players){
        if(!first)out<<',';
        first=false;
        out<<"{\"id\":"<<quoteJson(id)<<",\"team\":"<<quoteJson(p.team)<<",\"hp\":"<<p.hp
           <<",\"max\":"<<p.initialHp<<",\"at\":"<<quoteJson(p.location)<<",\"s\":"<<p.stun
           <<",\"m\":"<<p.stunCap<<",\"v\":"<<p.violations<<",\"cult\":"<<p.cultivationCount
           <<",\"prayer\":"<<p.prayer<<",\"knives\":"<<p.knifeRun<<",\"alive\":"<<p.alive<<",\"dq\":"<<p.disqualified<<",\"absent\":"<<p.absent
           <<",\"door\":"<<quoteJson(doorName(g.doors.at(id)))<<",\"window\":"<<quoteJson(windowName(g.windows.at(id)))
           <<",\"bag\":"<<itemsJson(p.inventory);
        if(p.aim)out<<",\"aim\":{\"id\":"<<p.aim->weaponId<<",\"at\":"<<quoteJson(p.aim->target)
                    <<",\"via\":"<<quoteJson(p.aim->penetrate)<<'}';
        out<<'}';
    }
    out<<"],\"ground\":{";
    first=true;
    for(const auto& [key,pile]:g.ground)if(!pile.empty()){
        if(!first)out<<',';
        first=false;
        out<<quoteJson(key)<<':'<<itemsJson(pile);
    }
    out<<"}";
    const auto& r=g.reportCase;
    if(r.active)out<<",\"rps\":{\"from\":"<<quoteJson(r.reporter)<<",\"to\":"<<quoteJson(r.accused)
                   <<",\"offer\":"<<r.offering<<",\"decision\":"<<(!r.offering&&r.intent==Intent::Accidental)<<",\"round\":"<<r.rounds+1<<",\"sudden\":"<<r.deathMode<<'}';
    out<<"}";
    return out.str();
}

// Scope the legacy CLI's text output to one transaction. Neither the logs nor
// hidden reaction windows are sent automatically to a shared tabletop.
struct Silence {
    ostringstream text;
    streambuf* old=cout.rdbuf(text.rdbuf());
    ~Silence(){cout.rdbuf(old);}
};
unique_ptr<Terminal> match;

string dispatch(const string& line){
    Silence capture;
    if(line.rfind("new ",0)==0){
        auto fields=split_ws(line);
        if(fields.size()!=3||line.size()>512)throw CommandError("Expected roster and consent flags.");
        auto seeds=parseRoster(fields[1],4);
        if(fields[2].size()!=seeds.size()||seeds.size()>12)throw CommandError("Invalid roster.");
        for(size_t i=0;i<seeds.size();++i){
            if(seeds[i].name!=string(1,static_cast<char>('A'+i))||
               fields[2].find_first_not_of("01")!=string::npos)throw CommandError("Invalid player or consent.");
            seeds[i].termsAccepted=fields[2][i]=='1';
        }
        if(fields[2].find('1')==string::npos)throw CommandError("No player present.");
        match=make_unique<Terminal>(Game(seeds));
    }else if(!match)throw CommandError("Create a match first.");
    else if(line.rfind("try ",0)==0){
        // Probe an independent world. Do not duplicate adjudication in JS.
        Terminal probe(match->inspectGame(),match->currentActionActor());
        return probe.boardInput(line.substr(4),true);
    }else if(line!="state")return match->boardInput(line,false);
    return "{\"kind\":\"state\",\"state\":"+boardState(*match)+"}";
}
}

string Terminal::boardInput(const string& input,bool preview){
    string line=canonicalPunctuation(trim(input));
    if(line.empty()||line.size()>512||line.find_first_of("\n\r")!=string::npos)
        throw CommandError("Enter one action.");
    const auto words=split_ws(fieldSeparated(line));
    if(words.empty())throw CommandError("Empty action.");
    string verb=lower(words[0]),kind="ok",ruling;
    const string actor=actionActor.value_or("");
    if(game.pendingDqReview.active||(!game.pendingViolation.active&&!game.reportCase.active&&game.winnerTeam()))
        throw CommandError("Match is over.");
    bool spent=false;
    auto audit=beginAuditedInput("board",actor,line);
    try{
        if(verb=="rep"||verb=="report"||verb=="point"||verb=="rps"||verb=="admit"||verb=="contest"||verb=="forfeit"||verb=="pass"||verb=="claim"){
            if(preview)throw CommandError("Only ordinary actions can be previewed.");
            const bool dispute=game.reportCase.active&&!game.reportCase.offering;
            const bool mayKeep=game.reportCase.violation.canKeep;
            switch(parseReportGlobal(line)){
                case Hearing::Admitted:ruling="admit";break;
                case Hearing::Forfeit:ruling="forfeit";break;
                case Hearing::ReporterWon:ruling="reporter";break;
                case Hearing::AccusedWon:ruling=mayKeep?"accused-kept":"accused";break;
                case Hearing::Pending:break;
            }
            if(actionActor&&!game.p(*actionActor).alive)actionActor.reset();
            kind=game.reportCase.active?"point":!dispute?"false-report":"judged";
        }else if(game.reportCase.active)throw CommandError("Point round required.");
        else if(!actionActor){
            if(preview||verb!="win"||words.size()!=2)throw CommandError("Choose the winner.");
            const bool corrected=game.pendingViolation.active;
            const auto& v=game.pendingViolation;
            const bool kept=corrected&&v.intent==Intent::Deliberate&&v.effectApplied&&v.canKeep;
            grant(words[1]);
            kind=kept?"kept":corrected?"callback":"win";
        }else{
            if(isMeta(verb)||verb=="admin"||words.size()>40)throw CommandError("Enter one player action.");
            Game before=game;
            spent=executeAction(actor,line);
            if(!spent&&lastActionOutcome!="accepted_action_right_retained")
                throw CommandError(lastActionDetail.empty()?"Action unavailable.":lastActionDetail);
            if(spent)spendRight(before,before,actor);
            if(preview&&game.pendingViolation.active)kind="violation";
            else if(game.automaticThirdStrikeResolved)kind="dq";
            else if(!spent)kind="retained";
        }
        // The UI undoes actions by replay. Avoid retaining a quadratic chain
        // of log-bearing CLI snapshots as well.
        undoStack.clear();
        completeAuditedInput(audit,"board",kind,"",spent);
    }catch(const exception& e){
        completeAuditedInput(audit,"board","invalid",e.what(),false);
        throw;
    }
    if(preview&&kind=="violation"){
        const auto& v=game.pendingViolation;
        return "{\"kind\":\"violation\",\"marked\":"+string(v.intent==Intent::Deliberate?"true":"false")+
               ",\"canKeep\":"+(v.canKeep&&v.effectApplied?"true":"false")+",\"state\":"+boardState(*this)+"}";
    }
    return "{\"kind\":"+quoteJson(kind)+",\"ruling\":"+quoteJson(ruling)+",\"state\":"+boardState(*this)+"}";
}
} // namespace ot

extern "C" const char* our_town_board(const char* line){
    static std::string result;
    try{result=ot::dispatch(line);}
    catch(const std::exception& e){result="{\"kind\":\"error\",\"error\":"+ot::quoteJson(e.what())+"}";}
    return result.c_str();
}

#ifndef __EMSCRIPTEN__
int main(){
    std::string line;
    while(std::getline(std::cin,line))std::cout<<our_town_board(line.c_str())<<std::endl;
}
#endif
