#include "ot/scenario.h"
#include "ot/self_test.h"
#include "ot/setup.h"
#include "ot/terminal.h"
#include "ot/auth.h"
#ifdef OT_HAS_X11_GUI
#include "ot/gui.h"
#endif
int main(int argc,char** argv){
    using namespace ot;
    try {
        string playersSpec,scenarioPath,scenarioCode,validateScenarioPath;double hp=4;bool test=false,agreeAll=false,scenarioTemplate=false;optional<bool> administratorDqReview,guiEnabled;vector<string> engineArguments;
        for(int i=1;i<argc;++i){
            string a=argv[i];
            if(a=="--gui"&&i+1<argc){guiEnabled=parseOnOff(argv[++i],"--gui");continue;}
            engineArguments.push_back(a);
            if(a=="--players"&&i+1<argc){playersSpec=argv[++i];engineArguments.push_back(playersSpec);}
            else if(a=="--hp"&&i+1<argc){hp=stod(argv[++i]);engineArguments.push_back(argv[i]);}
            else if(a=="--agree-all")agreeAll=true;
            else if(a=="--admin-dq-review"&&i+1<argc){administratorDqReview=parseOnOff(argv[++i],"--admin-dq-review");engineArguments.push_back(argv[i]);}
            else if(a=="--self-test")test=true;
            else if(a=="--scenario"&&i+1<argc){scenarioPath=argv[++i];engineArguments.push_back(scenarioPath);}
            else if(a=="--scenario-code"&&i+1<argc){scenarioCode=argv[++i];engineArguments.push_back(scenarioCode);}
            else if(a=="--validate-scenario"&&i+1<argc){validateScenarioPath=argv[++i];engineArguments.push_back(validateScenarioPath);}
            else if(a=="--print-scenario-template")scenarioTemplate=true;
            else if(a=="--help"){cout<<"Usage:\n  ./our_town [--gui on|off] [--players A:red[:HP[:auto|explicit]],B:blue[:HP[:auto|explicit]]] [--hp DEFAULT] [--admin-dq-review on|off] [--agree-all]\n  ./our_town --scenario FILE.otmap [--gui on|off] [--admin-dq-review on|off]\n  ./our_town --scenario-code 'OTMAP/1\\n...' [--gui on|off] [--admin-dq-review on|off]\n  ./our_town --validate-scenario FILE.otmap\n  ./our_town --print-scenario-template\n  ./our_town --self-test\n";return 0;}
            else throw RuleError("Unknown CLI option: "+a);
        }
        bool interactiveLaunch=playersSpec.empty()&&scenarioPath.empty()&&scenarioCode.empty()&&validateScenarioPath.empty()&&!scenarioTemplate&&!test;
        if(!guiEnabled&&interactiveLaunch){cout<<"Enable experimental graphical interface (on/off) [off] = ";string answer;if(getline(cin,answer)&&!trim(answer).empty())guiEnabled=parseOnOff(answer,"Graphical interface");else guiEnabled=false;}
        // Non-interactive tools must not require a graphical session.  This also
        // lets CI and support diagnostics work when a caller leaves --gui on.
        if(test){selfTest();return 0;}
        if(guiEnabled&&*guiEnabled){
#ifdef OT_HAS_X11_GUI
            const int guiResult=runX11TerminalGui(argv[0],engineArguments);
            if(guiResult!=2)return guiResult;
            cerr<<"GUI frontend is unavailable; continuing in terminal mode.\n";
#else
            cerr<<"GUI frontend is unavailable in this build; continuing in terminal mode.\n";
#endif
        }
        if(scenarioTemplate){printScenarioTemplate();return 0;}
        if(!validateScenarioPath.empty()){auto scenario=loadScenarioFile(validateScenarioPath);cout<<"OTMAP VALID: players="<<scenario.game.players.size()<<", turn="<<scenario.game.turn<<", phase="<<(scenario.game.phase==Phase::Standard?"standard":"compatibility")<<", action-right="<<(scenario.actionActor?*scenario.actionActor:"none")<<"\n"<<scenario.game.publicState();return 0;}
        int setupModes=!playersSpec.empty()+!scenarioPath.empty()+!scenarioCode.empty();if(setupModes>1)throw RuleError("Use only one of --players, --scenario, or --scenario-code.");
        optional<UserSession> userSession=authenticateConfiguredUser(cin,cout);
        Game g;
        optional<string> initialActor;
        if(!scenarioPath.empty()){auto scenario=loadScenarioFile(scenarioPath);g=std::move(scenario.game);initialActor=std::move(scenario.actionActor);}
        else if(!scenarioCode.empty()){replaceAll(scenarioCode,"\\n","\n");auto scenario=parseScenarioCode(scenarioCode);g=std::move(scenario.game);initialActor=std::move(scenario.actionActor);}
        else if(playersSpec.empty())g=interactiveSetup();else{bool enabled=administratorDqReview.value_or(false);auto roster=parseRoster(playersSpec,hp);if(!agreeAll)collectTerms(roster,enabled);g=Game(roster);g.administratorDqReviewEnabled=enabled;}
        if(administratorDqReview&&(!scenarioPath.empty()||!scenarioCode.empty()))g.administratorDqReviewEnabled=*administratorDqReview;
        Terminal(std::move(g),std::move(initialActor),{},std::move(userSession)).run();
    } catch(const exception& e){cerr<<"Fatal: "<<e.what()<<"\n";return 1;}
    return 0;
}
