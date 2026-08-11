#include "ot/terminal.h"
namespace ot {

ActionCommand Terminal::normalizeAction(string line) const{
        line=canonicalPunctuation(trim(line));
        auto parts=split_ws(fieldSeparated(line));
        if(parts.empty())throw CommandError("Empty action.");
        string c=lower(parts[0]);

        // cheat is a general deliberate-intent prefix for actor actions. Report,
        // Point/RPS, winner statements, and shell/meta statements are excluded.
        if(c=="cheat"){
            if(parts.size()<2)throw CommandError("Usage: cheat <actor-action>.");
            string inner=join(vector<string>(parts.begin()+1,parts.end())," ");
            ActionCommand marked=normalizeAction(inner);
            string v=lower(marked.verb);
            if(marked.deliberate||!isViolationTolerantVerb(v))
                throw CommandError("cheat prefixes only the declared Movement/Structures, Items, Combat/Control, and Aim/Fire actor actions.");
            marked.deliberate=true;
            return marked;
        }

        if(c=="teleport"){
            if(parts.size()!=2)throw CommandError("Usage: teleport <location>.");
            return {"move",{parts[1]},true};
        }

        // Postfix ? is the compatibility-proposal operator.
        if(parts.size()==1&&!c.empty()&&c.back()=='?'){
            string base=c.substr(0,c.size()-1);
            if(base=="compat"||base=="cs")return {"compat",{}};
            if(!isCompatWord(base))throw CommandError("Postfix ? proposes a compatibility step: knife? | rush? | pants? | finish?.");
            return {"compat",{compatWord(base)}};
        }
        if((c=="?"||c=="propose")&&parts.size()==2&&isCompatWord(parts[1]))return {"compat",{compatWord(parts[1])}};

        // Prefix/postfix ! executes an action. With an item it means fire; with
        // a standard action word it means execute that action using defaults.
        if(c=="!"){vector<string> a(parts.begin()+1,parts.end());return {"fire",a};}
        if(parts.size()>=1&&!c.empty()&&c.back()=='!'){
            string base=parts[0].substr(0,parts[0].size()-1),b=lower(base);
            vector<string> tail(parts.begin()+1,parts.end());
            if(b=="knife"||b=="stab")return {"knife",tail};
            if(b=="self"||b=="suplex"||b=="dog"||b=="wake")return {b,tail};
            tail.insert(tail.begin(),base);return {"fire",tail};
        }

        // Compact symbolic layer.
        if(c=="->"&&parts.size()==2)return {"move",{parts[1]}};
        if(c.rfind("->",0)==0&&c.size()>2)return {"move",{parts[0].substr(2)}};
        if(c.size()>1&&c[0]=='>'&&c[1]!='>')return {"move",{parts[0].substr(1)}};
        if(c=="+&*"||c=="+*")return {"pickup",{}};
        if(c.rfind("+@",0)==0)return {"symbolic-steal",{parts[0]}};
        if(c[0]=='+'&&c.size()>1){string x=parts[0].substr(1);if(!x.empty()&&x[0]=='#')x=x.substr(1);return {"get",{x}};}
        if(c.rfind("~#",0)==0)return {"convert",{parts[0].substr(2)}};
        if(c=="~knife"||c=="knife~")return {"convert",{"knife"}};
        if(c=="~s")return {"wake",{}};
        if(c=="~"||c=="~compat"||c=="compat~")return {"refuse",{}};
        if(c.rfind("~~>",0)==0){vector<string> a;if(c.size()>3)a.push_back(parts[0].substr(3));for(size_t i=1;i<parts.size();++i)a.push_back(parts[i]);return {"move",a,true};}
        if(c.rfind("~>",0)==0){vector<string> a;if(c.size()>2)a.push_back(parts[0].substr(2));for(size_t i=1;i<parts.size();++i)a.push_back(parts[i]);return {"move",a,true};}
        if(c=="-#*"||c=="-*")return {"drop",{"all"}};
        if(c[0]=='-'&&c.size()>1)return {"symbolic-drop",parts};
        if(c=="!*")return {"suplex",{}};
        if(c=="!!door"||c=="door!!")return {"dog",{}};
        if(c.rfind("!#",0)==0){vector<string> a={parts[0].substr(2)};for(size_t i=1;i<parts.size();++i)a.push_back(parts[i]);return {"fire",a};}
        if(c.rfind("\\@",0)==0||c.rfind("<@",0)==0)return {"pull",{parts[0].substr(2)}};

        // Contextual movement words are resolved only after an actor is known.
        if(parts.size()==1&&(c=="up"||c=="down"||c=="in"||c=="out"))return {"move",{c}};

        // A bare location is an implicit move.
        if(parts.size()==1){try{return {"move",{resolveLocation(parts[0])}};}catch(const CommandError&){} }

        // Property/direction variants: door B open | B door open | B open door.
        if(c=="door"&&parts.size()==3)return {lower(parts[2]),{parts[1]}};
        if(parts.size()==3&&lower(parts[1])=="door")return {lower(parts[2]),{parts[0]}};
        if(parts.size()==3&&lower(parts[2])=="door"&&(lower(parts[1])=="open"||lower(parts[1])=="close"||lower(parts[1])=="lock"))return {lower(parts[1]),{parts[0]}};
        if(parts.size()==2&&(lower(parts[1])=="open"||lower(parts[1])=="close"||lower(parts[1])=="lock"))return {lower(parts[1]),{parts[0]}};

        // Object-first variants: B.in move | gun aim B.out | gun fire ap.
        if(parts.size()>=2){
            string op=lower(parts[1]);
            if(op=="move"||op=="go")return {"move",{parts[0]}};
            if(op=="aim"){vector<string> a={parts[0]};for(size_t i=2;i<parts.size();++i)a.push_back(parts[i]);return {"aim",a};}
            if(op=="fire"||op=="shoot"){vector<string> a={parts[0]};for(size_t i=2;i<parts.size();++i)a.push_back(parts[i]);return {"fire",a};}
            if(op=="convert"||op=="toggle")return {"convert",{parts[0]}};
            if(op=="pull")return {"pull",{parts[0]}};
        }

        static const map<string,string> aliases={
            {"mv","move"},{"go","move"},{"walk","move"},{"run","move"},{"j31","jump31"},{"jump","jump31"},
            {"o","open"},{"c","close"},{"l","lock"},{"ctdbd","dog"},{"w","wake"},{"take-new","get"},
            {"toggle","convert"},{"switch","convert"},{"ap","combine"},{"ld","load"},{"pick","pickup"},{"collect","pickup"},
            {"take","steal"},{"cult","cultivate"},{"wand","cultivate"},{"stab","knife"},{"slash","knife"},{"selfhit","self"},
            {"sx","suplex"},{"drag","pull"},{"a","aim"},{"ad","aimdoor"},{"aw","aimwindow"},{"shoot","fire"},{"cs","compat"}
        };
        if(auto it=aliases.find(c);it!=aliases.end())c=it->second;
        vector<string> args(parts.begin()+1,parts.end());

        // Natural-language filler words have no semantic weight.
        if(c=="move"&&!args.empty()&&lower(args[0])=="to")args.erase(args.begin());
        if(c=="aim"&&args.size()>=2&&lower(args[1])=="at")args.erase(args.begin()+1);
        if(c=="fire"&&args.size()>=2&&lower(args[1])=="with")args.erase(args.begin()+1);
        if(c=="compat"&&!args.empty())args[0]=compatWord(args[0]);
        return {c,args};
    }

} // namespace ot
