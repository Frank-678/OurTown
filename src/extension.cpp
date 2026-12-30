#include "ot/extension.h"

namespace ot {

static string canonicalExtensionId(string id) {
    id=lower(trim(id));
    if(id.empty()||!isalnum((unsigned char)id.front()))throw RuleError("Extension ID must begin with a letter or digit.");
    for(unsigned char c:id)if(!isalnum(c)&&c!='.'&&c!='_'&&c!='-')throw RuleError("Extension ID may contain only letters, digits, '.', '_' and '-'.");
    return id;
}

void ExtensionRegistry::registerExtension(shared_ptr<IActionExtension> extension) {
    if(!extension)throw RuleError("Cannot register a null extension.");
    ExtensionMetadata metadata=extension->metadata();metadata.id=canonicalExtensionId(metadata.id);
    if(metadata.apiVersion!=kExtensionApiVersion)throw RuleError("Extension "+metadata.id+" targets API "+to_string(metadata.apiVersion)+", engine requires "+to_string(kExtensionApiVersion)+".");
    set<string> installedIds;for(const auto& existing:ordered_)installedIds.insert(canonicalExtensionId(existing->metadata().id));
    if(installedIds.count(metadata.id))throw RuleError("Duplicate extension ID: "+metadata.id+".");
    for(const string& dependency:metadata.dependencies)if(!installedIds.count(canonicalExtensionId(dependency)))throw RuleError("Extension "+metadata.id+" requires missing/late dependency "+dependency+".");
    static const set<string> reserved={
        "help","check","state","map","log","undo","language","defaults","quit","report","rep","point","rps","admit","contest","forfeit","claim","pass","win","grant",
        "move","jump","jump31","open","close","lock","dog","fly","get","convert","combine","load","drop","symbolic-drop","pickup","steal","symbolic-steal",
        "cultivate","knife","self","suplex","pull","wake","aim","aimdoor","aimwindow","fire","throw","compat","cs","refuse","kneel","pray",
        // Parser aliases and intent markers are reserved too: accepting one here
        // would create an extension command that normalization can never deliver.
        "mv","go","walk","run","j31","o","c","l","ctdbd","w","take-new","toggle","switch","ap","ld",
        "pick","collect","take","cult","wand","stab","slash","selfhit","sx","drag","a","ad","aw","shoot",
        "teleport","cheat","propose","up","down","in","out"
    };
    vector<string> canonicalVerbs;set<string> localVerbs;
    for(string verb:extension->verbs()){
        verb=lower(trim(verb));if(verb.empty()||reserved.count(verb))throw RuleError("Extension "+metadata.id+" declares an empty/reserved verb: "+verb+".");
        if(!localVerbs.insert(verb).second||commandOwners_.count(verb))throw RuleError("Extension verb collision: "+verb+".");
        canonicalVerbs.push_back(verb);
    }
    for(const string& verb:canonicalVerbs)commandOwners_[verb]=extension;
    ordered_.push_back(std::move(extension));
    stable_sort(ordered_.begin(),ordered_.end(),[](const auto& a,const auto& b){auto ma=a->metadata(),mb=b->metadata();if(ma.priority!=mb.priority)return ma.priority<mb.priority;return lower(ma.id)<lower(mb.id);});
}

const vector<shared_ptr<IActionExtension>>& ExtensionRegistry::ordered() const{return ordered_;}
bool ExtensionRegistry::handles(const string& verb) const{return commandOwners_.count(lower(verb));}
bool ExtensionRegistry::violationTolerant(const string& verb) const{auto it=commandOwners_.find(lower(verb));return it!=commandOwners_.end()&&it->second->violationTolerant(lower(verb));}

optional<ExtensionResult> ExtensionRegistry::beforeAction(const Game& game,const string& actor,const ActionCommand& command) const{
    for(const auto& extension:ordered_)if(auto result=extension->beforeAction(game,actor,command))return result;
    return nullopt;
}

ExtensionResult ExtensionRegistry::execute(Game& game,const string& actor,const ActionCommand& command) const{
    auto it=commandOwners_.find(lower(command.verb));if(it==commandOwners_.end())return {ExtensionStatus::CommandError,"No extension owns command: "+command.verb};return it->second->execute(game,actor,command);
}

bool ExtensionRegistry::applyIllegalEffect(Game& game,const string& actor,const ActionCommand& command,const string& reason) const{
    auto it=commandOwners_.find(lower(command.verb));return it!=commandOwners_.end()&&it->second->applyIllegalEffect(game,actor,command,reason);
}

void ExtensionRegistry::afterAction(const Game& game,const string& actor,const ActionCommand& command,bool violation) const{
    for(const auto& extension:ordered_)try{extension->afterAction(game,actor,command,violation);}catch(...){/* Observation hooks cannot corrupt an already-resolved transaction. */}
}

} // namespace ot
