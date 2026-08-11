#include "ot/scenario.h"
#include "ot/self_test.h"
#include "ot/setup.h"
#include "ot/terminal.h"
int main(int argc,char** argv){
    using namespace ot;
    try {
        string playersSpec,scenarioPath,scenarioCode,validateScenarioPath;double hp=4;bool test=false,agreeAll=false,scenarioTemplate=false;
        for(int i=1;i<argc;++i){string a=argv[i];if(a=="--players"&&i+1<argc)playersSpec=argv[++i];else if(a=="--hp"&&i+1<argc)hp=stod(argv[++i]);else if(a=="--agree-all")agreeAll=true;else if(a=="--self-test")test=true;else if(a=="--scenario"&&i+1<argc)scenarioPath=argv[++i];else if(a=="--scenario-code"&&i+1<argc)scenarioCode=argv[++i];else if(a=="--validate-scenario"&&i+1<argc)validateScenarioPath=argv[++i];else if(a=="--print-scenario-template")scenarioTemplate=true;else if(a=="--help"){cout<<"Usage:\n  ./our_town [--players A:red[:HP[:auto|explicit]],B:blue[:HP[:auto|explicit]]] [--hp DEFAULT] [--agree-all]\n  ./our_town --scenario FILE.otmap\n  ./our_town --scenario-code 'OTMAP/1\\n...'\n  ./our_town --validate-scenario FILE.otmap\n  ./our_town --print-scenario-template\n  ./our_town --self-test\n";return 0;}else throw RuleError("Unknown CLI option: "+a);}
        if(test){selfTest();return 0;}
        if(scenarioTemplate){printScenarioTemplate();return 0;}
        if(!validateScenarioPath.empty()){auto scenario=loadScenarioFile(validateScenarioPath);cout<<"OTMAP VALID: players="<<scenario.game.players.size()<<", turn="<<scenario.game.turn<<", phase="<<(scenario.game.phase==Phase::Standard?"standard":"compatibility")<<", action-right="<<(scenario.actionActor?*scenario.actionActor:"none")<<"\n"<<scenario.game.publicState();return 0;}
        int setupModes=!playersSpec.empty()+!scenarioPath.empty()+!scenarioCode.empty();if(setupModes>1)throw RuleError("Use only one of --players, --scenario, or --scenario-code.");
        Game g;
        optional<string> initialActor;
        if(!scenarioPath.empty()){auto scenario=loadScenarioFile(scenarioPath);g=std::move(scenario.game);initialActor=std::move(scenario.actionActor);}
        else if(!scenarioCode.empty()){replaceAll(scenarioCode,"\\n","\n");auto scenario=parseScenarioCode(scenarioCode);g=std::move(scenario.game);initialActor=std::move(scenario.actionActor);}
        else if(playersSpec.empty())g=interactiveSetup();else{auto roster=parseRoster(playersSpec,hp);if(!agreeAll)collectTerms(roster);g=Game(roster);}
        Terminal(std::move(g),std::move(initialActor)).run();
    } catch(const exception& e){cerr<<"Fatal: "<<e.what()<<"\n";return 1;}
    return 0;
}
