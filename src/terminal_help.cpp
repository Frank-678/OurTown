#include "ot/terminal.h"
namespace ot {

void Terminal::printHelp() const{
        optional<bool> actorDefaults;
        if(actionActor){
            actorDefaults=game.p(*actionActor).language.parameterDefaults;
            cout<<"\nHelp context: action-right holder "<<*actionActor
                <<"; parameter defaults="<<(*actorDefaults?"on":"off")<<".\n";
        }else{
            vector<string> enabled,disabled;
            for(const auto& [name,q]:game.players)(q.language.parameterDefaults?enabled:disabled).push_back(name);
            cout<<"\nHelp context: waiting for the next-contest winner; no player's defaults are active yet.\n"
                <<"  defaults=on players:  ["<<join(enabled,", ")<<"]\n"
                <<"  defaults=off players: ["<<join(disabled,", ")<<"]\n"
                <<"Universal explicit forms are shown first; conditional shortcuts are grouped below.\n";
        }
        cout << R"HELP(
=== Our Town Language OTL/1.6 ===
Every accepted surface form is normalized to one canonical action before rules execute.
ASCII and full-width ！ ？ ～ ｜ ， ： （ ） ＃ ＋ － ＞ ＜ ＠ are equivalent.

Action right
  A | @A | win A | grant A | >>A
  A -> move B.in | win A -> B.in

Core symbols
  ?  compatibility proposal: knife? | rush? | pants? | finish?
  !  execute/fire: knife! | gun! | #12! | ! | !#12
  ~  reverse/refuse: ~knife | ~#12 | ~s | ~compat | ~
  |  field separator: aim|gun|B.in|door
  +  acquire/pick: +knife | +gun | +bullet | +* | +@B/#12
  -  drop: -#12 | -knife | -*
  >  ordinary move: >B.in | ->B.in (illegal result derives accidental)
  ~~> marked-illegal move: ~~>B.in | ~>B.in | cheat B.in (legal base action is rejected)
  @/#/^  player / item / location sigils

Movement and structures
  move B.in | mv to B.in | B.in move | B.in | >B/in
  up | down | in | out              actor-relative movement
  t1 | t1.in | t1.out | t2 | t3    t1 defaults to t1.in
  open B | door B open | B door open | B open door
  jump t1.out | jump B.roof | jump t1.in
  jump31 | j31                       legacy shorthand for jump t1.in from t3
  fly church | fly t1.out | fly t3   requires an eligible, immediately preceding Dog action
  dog | ctdbd | !!door

Items
  get knife [normal|flying from the third consecutive knife] | get gun | get bullet | +knife | +gun | +bullet
  convert #12 | ~#12 | ~knife
  combine bullet bullet
  load gun bullet
  drop all | drop #3 #8 | -* | -#3|-#8
  pickup | +*
  steal B #12 | +@B/#12
  selectors: #12 | gun | gun[2] | knife/n | knife/f | bullet | ap | wand

Combat and control
  knife knife/n | knife #12
  self knife/n | self #12
  suplex | !*
  pull B | <@B
  wake | ~s

Aim and fire
  aim gun B.in via door|window
  shoot gun normal|ap via door|window
  fire gun normal|ap | fire #12 normal|ap | #12!
  throw knife/f | throw #12
  Direct shooter -> door/window fire is rejected.
  Door line: shooter -> X.out people -> X.door -> X.in people.
  Window line: shooter -> X.window -> X.in people.
  Normal stops at the nearest nonempty entity layer; AP hits every layer.

Cultivation / violation / Report
  kneel | pray | pray | pray peace (or pray rain)   four separate church actions
  cultivate normal|flying          (choice required on first cultivation)
  cheat <actor-action>              deliberate prefix for state-changing actor actions
  cheat move B.roof | teleport B.roof | ~~>B.roof | ~>B.roof
  A marked action is accepted only if its unmarked base action is currently illegal.
  report A on B | rep A B | @A!@B
  claim C | pass                     claim a teammate Report or let it stand
  admit | contest                    accept the accidental penalty or escalate irrevocably
  point r s | rps rock scissors | (r:s) | forfeit   deliberate case only
  Intent cannot be typed: ordinary syntax derives accidental; marked syntax derives deliberate.
  After a winner is set, a well-formed but illegal actor action becomes a provisional violation.
  Unreported accidental actions roll back. Deliberate effects may stand if unreported or defended successfully, except harm to others.
  Report availability is never announced. Entering the next contest winner triggers CALLBACK.

Read-only adjudication tools
  check(open B)                     current action-right holder
  check(A -> open B)                explicit player; works before a winner is submitted
  Returns LEGAL / INVALID / VIOLATION, intent, severity 0-3, and rollback/preservation effect.
  check is audit-recorded but never changes state, V, turn, or action right.

1v1 compatibility
  knife? -> rush? -> pants? -> finish?
  Either player may contribute the next expected step.
  refuse | ~compat | ~              (switches to Standard; action right retained)
)HELP";

        if(!actorDefaults || *actorDefaults){
            cout<<(actorDefaults?"\nDefaults enabled for the current player\n":"\nConditional shortcuts: only if the submitted winner has defaults=on\n");
            cout << R"HELP(
  open | close | lock               adjacent house
  get                               knife
  convert                           first knife
  combine                           first two ordinary bullets
  load                              first compatible gun + bullet
  drop                              all carried items
  steal B                           B's first item
  cultivate                         normal knife on first cultivation
  knife | self                      first normal knife
  pull                              sole eligible target
  aim B.in via door|window          first gun, otherwise first flying knife
  shoot via door|window             aimed weapon + first loaded gun round
  fire | !                          aimed weapon + first loaded gun round
  throw                             aimed flying knife
  compat | compat?                  current expected compatibility step
)HELP";
        }else if(actorDefaults){
            cout << R"HELP(
Defaults disabled for the current player
  Omitted action parameters are invalid. Use the explicit forms shown above.
)HELP";
        }

        cout << R"HELP(

Free shell statements
  check(...) | query dog|fly | query move <loc> | query jump <loc>
  query me|state|map|log [N] | state | me | map | log [20] | history [20] | admin review | undo | language | symbols | defaults | help | quit
  'defaults' shows each player's immutable pre-match parameter-default setting.

Inactive by explicit design in this profile: identity victory,
and load/defend/fire Report.
==================================
)HELP";
        if(extensions&&!extensions->ordered().empty()){
            cout<<"\nLoaded extensions (deterministic order)\n";
            for(const auto& extension:extensions->ordered()){auto metadata=extension->metadata();cout<<"  "<<lower(metadata.id)<<"@"<<metadata.version<<" priority="<<metadata.priority<<" verbs=["<<join(extension->verbs(),", ")<<"]\n";}
        }
    }

void Terminal::printLanguage() const{
        cout<<"language OTL version "<<OT_LANGUAGE_VERSION_STRING<<"; profile core; report point; victory team-elimination; "
              "church peace-rain; identity off; ldf-report off;\n";
        cout<<"pipeline: Unicode punctuation -> tokens -> aliases/object-order -> player-scoped defaults -> canonical action -> rule transaction.\n";
        if(actionActor)cout<<"active default context: "<<*actionActor<<"="<<(game.p(*actionActor).language.parameterDefaults?"on":"off")<<".\n";
        else cout<<"active default context: none while waiting for the next-contest winner; use 'defaults' for the per-player table.\n";
        cout<<"extensions: "<<(extensions?extensions->ordered().size():0)<<" loaded; extension API="<<kExtensionApiVersion<<".\n";
    }

void Terminal::printMap() const{
        cout<<"Locations:\n  tower.1.in / tower.1.out / tower.2 / tower.3 / arena / church\n"
              "  t1 and tower.1 resolve to tower.1.in; only tower.1.in connects upward.\n"
              "  tower.2 -> tower.1.out is a one-way no-damage jump.\n";
        for(auto& [h,p]:game.players)cout<<"  "<<h<<".in / "<<h<<".out / "<<h<<".roof  (also "<<h<<":inside etc.)\n";
    }

void Terminal::printDefaultSettings() const{cout<<"Per-player parameter defaults:\n";for(const auto& [name,q]:game.players)cout<<"  "<<name<<" = "<<(q.language.parameterDefaults?"on":"off")<<"\n";}

void Terminal::printMe(const string& a) const{cout<<game.p(a).name<<" => "<<game.publicState();}

void Terminal::printLog(int n) const{int s=max(0,(int)game.log.size()-n);for(int i=s;i<(int)game.log.size();++i)if(game.log.isPublic(i))cout<<"  ["<<i+1<<"] "<<game.log[i]<<"\n";}

void Terminal::printQuery(const vector<string>& parts) const{
        if(parts.size()<2)throw CommandError("Usage: query dog|fly | query move <location> | query jump <location> | query me|state|map|log [N].");
        string subject=lower(parts[1]);
        if(subject=="me"){if(!actionActor)throw RuleError("No current action-right holder.");printMe(*actionActor);return;}
        if(subject=="state"){cout<<game.publicState();return;}
        if(subject=="map"){printMap();return;}
        if(subject=="log"){int count=20;if(parts.size()==3)count=stoi(parts[2]);else if(parts.size()!=2)throw CommandError("Usage: query log [N].");printLog(count);return;}
        if(!actionActor)throw RuleError("No current action-right holder. Query an actor-independent subject or wait for an action right.");
        const string& actor=*actionActor;
        if(subject=="dog"||subject=="fly"){
            bool available=subject=="dog"?(game.dogWindow.active&&game.dogWindow.owner==actor):(game.flyWindow.active&&game.flyWindow.owner==actor);
            cout<<"QUERY "<<subject<<": "<<(available?"available.":"unavailable.")<<"\n";
            return;
        }
        if((subject=="move"||subject=="jump")){
            if(parts.size()!=3)throw CommandError("Usage: query "+subject+" <location>.");
            string dst=resolveMovementTarget(actor,parts[2]);const string& src=game.p(actor).location;
            if(subject=="move"){
                if(auto landing=game.walkDestination(src,dst))cout<<"QUERY move: legal."<<(*landing==dst?"":" Stops at "+*landing+".")<<"\n";
                else if(game.canJump(src,dst))cout<<"QUERY move: unavailable; this edge requires jump.\n";
                else cout<<"QUERY move: unavailable.\n";
            }else{
                if(game.canJump(src,dst))cout<<"QUERY jump: legal.\n";
                else if(game.canMove(src,dst))cout<<"QUERY jump: unavailable; this edge requires move.\n";
                else cout<<"QUERY jump: unavailable.\n";
            }
            return;
        }
        throw CommandError("Unknown query subject. Use query dog|fly|move|jump|me|state|map|log.");
    }

bool Terminal::meta(const vector<string>& parts){
        if(parts.empty()) return true;
        string c=lower(parts[0]);
        if(c=="help"||c=="?"||c==":help"){printHelp();return true;}
        if(c=="query"||c=="inspect"){printQuery(parts);return true;}
        if(c=="defaults"){printDefaultSettings();return true;}
        if(c=="language"||c=="lang"||c=="syntax"||c=="grammar"||c=="symbols"||c=="rules"){printLanguage();cout<<"Use 'help' for the executable surface forms; LANGUAGE.md contains the normative grammar and type system.\n";return true;}
        if(c=="state"||c=="status"||c==":state"){cout<<game.publicState();return true;}
        if(c=="map"||c=="locations"){printMap();return true;}
        if(c=="log"||c==":log"){int n=20;if(parts.size()>1)n=stoi(parts[1]);printLog(n);return true;}
        if(c=="history"){int n=20;if(parts.size()>1)n=stoi(parts[1]);printUserHistory(n);return true;}
        if(c=="me"||c=="items"){if(actionActor)printMe(*actionActor);else cout<<"No current action-right holder.\n";return true;}
        if(c=="undo"||c==":undo"){if(undoStack.empty())cout<<"Nothing to undo.\n";else{game=undoStack.back();undoStack.pop_back();actionActor.reset();cout<<"Last successful state transition undone.\n";}return true;}
        if(c=="quit"||c=="exit"||c==":quit"){quit=true;return true;}
        return false;
    }

} // namespace ot
