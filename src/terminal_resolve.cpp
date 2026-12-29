#include "ot/terminal.h"
#include "ot/resolver.h"
namespace ot {

string Terminal::resolvePlayer(string t) const{
        return resolvePlayerToken(game,std::move(t));
    }

string Terminal::resolveHouse(string t) const{
        return resolveHouseToken(game,std::move(t));
    }

string Terminal::resolveLocation(string t) const{
        return resolveLocationToken(game,std::move(t));
    }

string Terminal::resolveMovementTarget(const string& actor,string t) const{
        return resolveMovementTargetToken(game,actor,std::move(t));
    }

AmmoType Terminal::parseAmmo(string t){t=lower(t);if(t=="n"||t=="normal"||t=="std")return AmmoType::Normal;if(t=="ap"||t=="armor-piercing"||t=="piercing")return AmmoType::AP;throw CommandError("Ammo must be normal|n or ap.");}

KnifeMode Terminal::parseKnifeMode(string t){t=lower(t);if(t=="n"||t=="normal")return KnifeMode::Normal;if(t=="f"||t=="fly"||t=="flying")return KnifeMode::Flying;throw CommandError("Knife mode must be normal|n or flying|f.");}

Throw Terminal::parseThrow(string t){t=lower(t);if(!t.empty()&&t[0]=='\'')t=t.substr(1);if(t=="r"||t=="rock")return Throw::Rock;if(t=="p"||t=="paper")return Throw::Paper;if(t=="s"||t=="scissors"||t=="scissor")return Throw::Scissors;throw CommandError("Throw must be rock/r, paper/p, or scissors/s.");}

int Terminal::resolveItem(const string& actor,string tok,optional<ItemKind> kind,optional<KnifeMode> km,optional<AmmoType> at) const{
        const Player& p=game.p(actor);tok=lower(trim(tok));if(!tok.empty()&&tok[0]=='#')tok=tok.substr(1);
        if(!tok.empty()&&all_of(tok.begin(),tok.end(),::isdigit)){int id=stoi(tok);
            if(none_of(p.inventory.begin(),p.inventory.end(),[&](const Item& x){return x.id==id;}))
                throw CommandError("Unknown carried item #"+to_string(id)+" for "+actor+".");
            const Item& x=game.item(p,id);if(kind&&x.kind!=*kind)throw RuleError("Item #"+to_string(id)+" has the wrong kind.");if(km&&(x.kind!=ItemKind::Knife||x.knifeMode!=*km))throw RuleError("Knife mode mismatch.");if(at&&(x.kind!=ItemKind::Bullet||x.ammoType!=*at))throw RuleError("Bullet type mismatch.");return id;}
        int ordinal=1;auto lb=tok.find('['),rb=tok.find(']');if(lb!=string::npos&&rb==tok.size()-1){ordinal=stoi(tok.substr(lb+1,rb-lb-1));tok=tok.substr(0,lb);}if(tok=="gun")kind=ItemKind::Gun;else if(tok=="knife"||tok=="knife/n"||tok=="nknife"||tok=="normal-knife"){kind=ItemKind::Knife;if(tok!="knife")km=KnifeMode::Normal;}else if(tok=="knife/f"||tok=="fknife"||tok=="flying-knife"){kind=ItemKind::Knife;km=KnifeMode::Flying;}else if(tok=="bullet"||tok=="ammo"){kind=ItemKind::Bullet;}else if(tok=="ap"){kind=ItemKind::Bullet;at=AmmoType::AP;}else if(tok=="wand")kind=ItemKind::Wand;else throw CommandError("Cannot resolve item selector: "+tok);
        int seen=0;for(auto& x:p.inventory){if(kind&&x.kind!=*kind)continue;if(km&&(x.kind!=ItemKind::Knife||x.knifeMode!=*km))continue;if(at&&(x.kind!=ItemKind::Bullet||x.ammoType!=*at))continue;if(++seen==ordinal)return x.id;}throw RuleError("No carried item matches selector.");
    }

string Terminal::adjacentHouse(const string& actor) const{
        const auto& l=game.loc(game.p(actor).location);
        if((l.kind==LocKind::HouseInside||l.kind==LocKind::HouseOutside)&&!l.house.empty())return l.house;
        throw RuleError("No house default is available here; name the house explicitly.");
    }

int Terminal::defaultAimedWeapon(const string& actor) const{
        const Player& q=game.p(actor);
        if(!q.aim)throw RuleError("No aimed weapon is available as the default.");
        return q.aim->weaponId;
    }

vector<int> Terminal::firstItems(const string& actor,ItemKind kind,int count,optional<KnifeMode> km,optional<AmmoType> at) const{
        vector<int> out;
        for(const auto& x:game.p(actor).inventory){
            if(x.kind!=kind)continue;
            if(km&&(x.kind!=ItemKind::Knife||x.knifeMode!=*km))continue;
            if(at&&(x.kind!=ItemKind::Bullet||x.ammoType!=*at))continue;
            out.push_back(x.id);if((int)out.size()==count)break;
        }
        if((int)out.size()!=count)throw RuleError("Not enough matching carried items for the contextual default.");
        return out;
    }

string Terminal::defaultPullTarget(const string& actor) const{
        const Player& q=game.p(actor);const auto& lo=game.loc(q.location);vector<string> candidates;
        for(const auto& [n,t]:game.players)if(n!=actor&&t.alive){const auto& up=game.loc(t.location);if(up.z==lo.z+1&&up.projection==lo.projection)candidates.push_back(n);}
        if(candidates.size()!=1)throw RuleError("Pull target default requires exactly one eligible player; name the target.");
        return candidates.front();
    }

void Terminal::requireParameterDefaults(const string& actor,const string& omitted) const{
        if(!game.p(actor).language.parameterDefaults)
            throw CommandError(actor+" disabled parameter defaults; explicitly provide "+omitted+".");
    }

bool Terminal::isCompatWord(const string& t){string x=lower(t);return x=="knife"||x=="smallknife"||x=="small-knife"||x=="rush"||x=="rushhome"||x=="rush-home"||x=="pants"||x=="finish";}

string Terminal::compatWord(string t){t=lower(t);if(t=="knife"||t=="smallknife")return "small-knife";if(t=="rush"||t=="rushhome")return "rush-home";return t;}

} // namespace ot
