#include "ot/terminal.h"
namespace ot {

void Terminal::parseReportGlobal(string line){
        game.log.setTurn(game.turn);
        line=canonicalPunctuation(trim(line));string compact=lower(line);
        if(compact.size()>=5&&compact.front()=='('&&compact.back()==')'&&(compact.find(':')!=string::npos||compact.find('|')!=string::npos)){
            string z=compact.substr(1,compact.size()-2);auto pos=z.find(':');if(pos==string::npos)pos=z.find('|');Game before=game;game.pointRound(parseThrow(trim(z.substr(0,pos))),parseThrow(trim(z.substr(pos+1))));undoStack.push_back(before);for(size_t i=before.log.size();i<game.log.size();++i)if(game.log.isPublic(i))cout<<"  - "<<game.log[i]<<"\n";applyRestoredActionRight();return;
        }
        auto parts=split_ws(fieldSeparated(line));if(parts.empty())throw RuleError("Empty Report statement.");string c=lower(parts[0]);
        if(c.rfind("@",0)==0&&c.find("!@")!=string::npos){ // @A!@B
            auto bang=c.find("!@");string reporter=c.substr(1,bang-1);string accused=c.substr(bang+2);if(accused.find(':')!=string::npos)throw RuleError("Report intent is derived from movement syntax; omit :a/:d.");Game before=game;game.report(resolvePlayer(reporter),resolvePlayer(accused));undoStack.push_back(before);for(size_t i=before.log.size();i<game.log.size();++i)if(game.log.isPublic(i))cout<<"  - "<<game.log[i]<<"\n";return;}
        if(c=="report"||c=="rep"){
            string reporter,accused;
            if(parts.size()==4&&lower(parts[2])=="on"){reporter=resolvePlayer(parts[1]);accused=resolvePlayer(parts[3]);}
            else if(c=="rep"&&parts.size()==3){reporter=resolvePlayer(parts[1]);accused=resolvePlayer(parts[2]);}
            else if(actionActor&&parts.size()==2){reporter=*actionActor;accused=resolvePlayer(parts[1]);}
            else throw RuleError("Usage: report A on B | rep A B; with a current actor: report B. Intent is derived from movement syntax.");
            Game before=game;game.report(reporter,accused);undoStack.push_back(before);for(size_t i=before.log.size();i<game.log.size();++i)if(game.log.isPublic(i))cout<<"  - "<<game.log[i]<<"\n";return;
        }
        if(c=="point"||c=="rps"){if(parts.size()!=3)throw RuleError("Usage: point <reporter-throw> <accused-throw>");Game before=game;game.pointRound(parseThrow(parts[1]),parseThrow(parts[2]));undoStack.push_back(before);for(size_t i=before.log.size();i<game.log.size();++i)if(game.log.isPublic(i))cout<<"  - "<<game.log[i]<<"\n";applyRestoredActionRight();return;}
        throw RuleError("Expected Report/point command.");
    }

} // namespace ot
