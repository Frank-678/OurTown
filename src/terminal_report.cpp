#include "ot/terminal.h"
namespace ot {

Hearing Terminal::parseReportGlobal(string line){
    game.log.setTurn(game.turn);
    line=canonicalPunctuation(trim(line));
    const auto parts=split_ws(fieldSeparated(line));
    if(parts.empty())throw RuleError("Empty Report statement.");
    const string c=lower(parts[0]);
    Game before=game;
    Hearing result=Hearing::Pending;
    if(game.reportCase.offering){
        if(c=="pass"&&parts.size()==1)game.claimReport(nullopt);
        else if(c=="claim"&&parts.size()==2)game.claimReport(resolvePlayer(parts[1]));
        else throw CommandError("Use claim PLAYER or pass.");
    }else if(c=="admit"||c=="contest"||c=="forfeit"){
        if(parts.size()!=1)throw CommandError("Report responses take no arguments.");
        result=game.answerReport(c);
    }else if(c=="point"||c=="rps"){
        if(parts.size()!=3)throw CommandError("Usage: point <reporter-throw> <accused-throw>");
        result=game.pointRound(parseThrow(parts[1]),parseThrow(parts[2]));
    }else if(line.size()>=5&&line.front()=='('&&line.back()==')'){
        const auto z=lower(line.substr(1,line.size()-2));
        auto pos=z.find_first_of(":|");
        if(pos==string::npos)throw CommandError("Expected (r|s) or (r:s).");
        result=game.pointRound(parseThrow(trim(z.substr(0,pos))),parseThrow(trim(z.substr(pos+1))));
    }else{
        string reporter,accused;
        const auto bang=c.find("!@");
        if(parts.size()==1&&c.front()=='@'&&bang!=string::npos){
            reporter=c.substr(1,bang-1);accused=c.substr(bang+2);
            if(accused.find(':')!=string::npos)throw CommandError("Omit :a/:d.");
        }else if(c=="report"||c=="rep"){
            if(parts.size()==4&&lower(parts[2])=="on"){reporter=parts[1];accused=parts[3];}
            else if(c=="rep"&&parts.size()==3){reporter=parts[1];accused=parts[2];}
            else if(actionActor&&parts.size()==2){reporter=*actionActor;accused=parts[1];}
            else throw CommandError("Usage: report A on B | rep A B; with a current actor: report B.");
        }else throw CommandError("Expected Report, admit, contest, point or forfeit.");
        game.report(resolvePlayer(reporter),resolvePlayer(accused));
    }
    for(size_t i=before.log.size();i<game.log.size();++i)
        if(game.log.isPublic(i))cout<<"  - "<<game.log[i]<<"\n";
    undoStack.push_back(std::move(before));
    if(result!=Hearing::Pending)actionActor.reset();
    return result;
}

} // namespace ot
