#include "ot/self_test.h"
#include "ot/scenario.h"
#include "ot/setup.h"
#include "ot/terminal.h"
namespace ot {
void selfTest() {
#ifdef _WIN32
    _putenv_s("OUR_TOWN_ADMIN_PASSWORD","self-test-admin");
#else
    setenv("OUR_TOWN_ADMIN_PASSWORD","self-test-admin",1);
#endif
    // 1. Open-door sprint across houses.
    {
        Game g({{"A","r"},{"B","b"}},4);
        g.phase=Phase::Standard;
        g.openDoor("A","A");
        g.openDoor("B","B");
        g.move("A",Game::inside("B"));
        if(g.p("A").location!=Game::inside("B")) throw runtime_error("door sprint failed");
    }
    // 2. Closed destination door stops ground movement at outside.
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},4);
        g.phase=Phase::Standard;
        g.openDoor("A","A");
        g.move("A",Game::inside("B"));
        if(g.p("A").location!=Game::outside("B")) throw runtime_error("closed-door stop failed");
    }
    // 3. Tower 3 is not on the house-roof plane for flying knives.
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},4);
        g.phase=Phase::Standard;

        // The ladder is bidirectional.
        g.move("A",Game::roof("A"));
        g.move("A",Game::inside("A"));

        // House ownership never restricts ladder use.
        g.openDoor("A","A");
        g.openDoor("B","B");
        g.move("A",Game::inside("B"));
        g.move("A",Game::roof("B"));

        // Roof -> outside and tower.3 -> roof are one-way jumps.
        g.jump("A",Game::outside("B"));
        bool outsideToRoofRejected=false;
        try { g.jump("A",Game::roof("B")); } catch(const CommandError&) { outsideToRoofRejected=true; }
        if(!outsideToRoofRejected) throw runtime_error("outside-to-roof reverse jump was accepted");

        g.p("A").location=Game::tower(3);
        g.jump("A",Game::roof("B"));
        bool roofToTowerRejected=false;
        try { g.move("A",Game::tower(3)); } catch(const RuleError&) { roofToTowerRejected=true; }
        if(!roofToTowerRejected) throw runtime_error("roof-to-tower.3 reverse jump was accepted");
    }
    // 4. Tower 3 is not on the house-roof plane for flying knives.
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},4);
        g.phase=Phase::Standard;
        g.openDoor("A","A");
        g.move("A",Game::towerOutside());
        g.move("A",Game::tower(1));
        g.move("A",Game::tower(2));
        g.move("A",Game::tower(3));
        int k=g.getKnife("A").id;
        g.convertKnife("A",k);
        bool rejected=false;
        try { g.aim("A",k,Game::roof("B")); } catch(const RuleError&) { rejected=true; }
        if(!rejected) throw runtime_error("tower3/roof flying-knife geometry failed");
    }
    // 5. Gun may mix normal/AP rounds and AP penetration destroys the structure.
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},4);
        g.phase=Phase::Standard;
        g.openDoor("A","A");
        g.move("A","arena");
        int gun=g.getGun("A").id;
        int b1=g.getBullet("A").id;
        int b2=g.getBullet("A").id;
        int b3=g.getBullet("A").id;
        int ap=g.combineAP("A",b1,b2).id;
        g.loadGun("A",gun,ap);
        g.loadGun("A",gun,b3);
        if(g.item(g.p("A"),gun).loaded.size()!=2) throw runtime_error("mixed chamber failed");
        g.aim("A",gun,Game::inside("B"),"door");
        g.fireGun("A",gun,AmmoType::AP);
        if(g.doors["B"]!=DoorState::Destroyed) throw runtime_error("AP breach failed");
    }
    // 6. Aim survives load but an unrelated own action cancels it.
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},4);
        g.phase=Phase::Standard;
        g.openDoor("A","A");
        g.move("A","arena");
        int gun=g.getGun("A").id;
        int bullet=g.getBullet("A").id;
        g.aim("A",gun,Game::outside("B"));
        g.loadGun("A",gun,bullet);
        if(!g.p("A").aim) throw runtime_error("aim/load persistence failed");
        g.getKnife("A");
        if(g.p("A").aim) throw runtime_error("unrelated action did not cancel aim");
    }
    // 7. Consecutive own knife acquisitions force the second knife flying.
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},4);
        g.phase=Phase::Standard;
        int k1=g.getKnife("A").id;
        g.getGun("B"); // opponent action does not break A's own-action chain
        int k2=g.getKnife("A").id;
        if(g.item(g.p("A"),k1).knifeMode!=KnifeMode::Normal || g.item(g.p("A"),k2).knifeMode!=KnifeMode::Flying)
            throw runtime_error("consecutive knife rule failed");
    }
    // 8. Raw suplex + stun-cap mechanical formula.
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},4);
        g.phase=Phase::Standard;
        g.openDoor("A","A");g.openDoor("B","B");
        g.move("A","arena");g.move("B","arena");
        g.suplex("A");
        if(g.p("B").stun!=2||g.p("B").stunCap!=3) throw runtime_error("suplex stun failed");
        g.applyStun(g.p("B"),2); // T=4>M=3 => S=3, M=2
        if(g.p("B").stun!=3||g.p("B").stunCap!=2) throw runtime_error("stun cap branch failed");
        g.applyStun(g.p("B"),1); // S>M; mechanical rule pushes S to old M=2, M=1
        if(g.p("B").stun!=2||g.p("B").stunCap!=1) throw runtime_error("S>M mechanical branch failed");
    }
    // 9. Close-the-Door-and-Beat-the-Dog trigger/effect.
    {
        Game g({{"A","r"},{"B","b"}},4);
        g.phase=Phase::Standard;
        g.openDoor("A","A");
        g.openDoor("B","B");
        g.move("B",Game::outside("A"));
        g.closeDoor("A","A");
        g.openDoor("B","A");
        if(!g.dogWindow.active) throw runtime_error("dog trigger failed");
        g.dog("A");
        if(g.p("A").location!=Game::outside("A")||g.p("B").location!=Game::inside("A")||g.doors["A"]!=DoorState::Closed)
            throw runtime_error("dog effect failed");
    }
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},4);
        g.phase=Phase::Standard;
        // C is inside A's house, but C is not its owner. B opening A's door
        // must not arm the ownership-specific reaction for C.
        g.p("A").location="arena";
        g.p("C").location=Game::inside("A");
        g.p("B").location=Game::outside("A");
        g.openDoor("B","A");
        if(g.dogWindow.active) throw runtime_error("non-owner dog trigger was accepted");
    }
    // 10. Reporter win on deliberate violation: rollback, -2.5 HP, V+1.
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},4);
        g.phase=Phase::Standard;
        g.deliberateMove("A","arena");
        g.report("B","A");
        g.pointRound(Throw::Rock,Throw::Scissors);
        if(g.p("A").location!=Game::inside("A")||fabs(g.p("A").hp-1.5)>1e-9||g.p("A").violations!=1)
            throw runtime_error("report rollback failed");
    }
    // 11. C-class accused win preserves the confirmed self-teleport special case.
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},4);
        g.phase=Phase::Standard;
        g.deliberateMove("A","arena");
        g.report("B","A");
        g.pointRound(Throw::Rock,Throw::Paper); // accused wins
        g.pointRound(Throw::Rock,Throw::Rock);  // tie
        g.pointRound(Throw::Paper,Throw::Paper);// tie -> accused wins after round 3
        if(g.p("A").location!="arena"||g.p("A").violations!=1||fabs(g.p("B").hp-3.5)>1e-9)
            throw runtime_error("C-class preservation failed");
    }
    // 12. No Report before next contest: keep a deliberate move, V+1, no HP penalty.
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},4);
        g.phase=Phase::Standard;
        g.deliberateMove("A","arena");
        g.exOfficioIfNeeded();
        if(g.p("A").location!="arena"||g.p("A").violations!=1||fabs(g.p("A").hp-4)>1e-9)
            throw runtime_error("D-class correction failed");
    }
    // 13. A confirmed DQ preserves inventory rather than treating it as natural death.
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},10);
        g.phase=Phase::Standard;
        g.getGun("A");
        g.p("A").violations=3;g.disqualifyIfThird(g.p("A"));
        if(g.p("A").alive||!g.p("A").disqualified||g.p("A").inventory.empty())
            throw runtime_error("third-violation DQ semantics failed");
    }
    // 14. False Report costs 0.5 HP and is not a violation.
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},4);
        g.phase=Phase::Standard;
        g.report("A","B");
        if(fabs(g.p("A").hp-3.5)>1e-9||g.p("A").violations!=0) throw runtime_error("false report failed");
    }
    // 15. Cultivation #1 creates chosen knife; #3 grants +1 HP.
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},4);
        g.phase=Phase::Standard;
        g.openDoor("A","A");g.move("A",Game::towerOutside());g.move("A",Game::tower(1));g.move("A",Game::tower(2));g.move("A",Game::tower(3));g.pickupAll("A");
        g.cultivate("A",KnifeMode::Flying);g.cultivate("A",nullopt);g.cultivate("A",nullopt);
        if(g.p("A").cultivationCount!=3||fabs(g.p("A").hp-5)>1e-9) throw runtime_error("cultivation failed");
    }
    // 16-17. Compatibility start, refusal, and full finishing sequence.
    {
        Game g({{"A","r"},{"B","b"}},4);
        if(g.phase!=Phase::Compatibility) throw runtime_error("compat start failed");
        g.compatAction("A","knife");g.compatAction("A","rush");g.refuseCompat("A");
        if(g.phase!=Phase::Standard) throw runtime_error("compat refusal failed");
    }
    {
        Game g({{"A","r"},{"B","b"}},4);
        g.compatAction("A","knife");g.compatAction("A","rush");g.compatAction("A","pants");g.compatAction("A","finish");
        if(g.p("B").alive) throw runtime_error("compat finish failed");
    }
    // 18. Compatibility progress is joint and survives contributor changes.
    {
        Game g({{"A","r"},{"B","b"}},4);
        g.compatAction("A","knife");g.compatAction("B","rush");g.compatAction("A","pants");g.compatAction("B","finish");
        if(g.p("A").alive) throw runtime_error("cross-controller compatibility failed");
    }
    // 19. Initial/current HP are independent per-player fields.
    {
        vector<tuple<string,string,double>> roster={{"A","r",5.0},{"B","b",6.5},{"C","g",3.0}};
        Game g(roster);
        if(fabs(g.p("A").hp-5.0)>1e-9||fabs(g.p("B").hp-6.5)>1e-9||fabs(g.p("C").initialHp-3.0)>1e-9)
            throw runtime_error("personal HP initialization failed");
    }
    // 20. Compatibility proposal and object/direction variants normalize canonically.
    {
        Terminal t(Game({{"A","r"},{"B","b"}},4));
        if(t.normalizeAction("knife?").canonical()!="compat small-knife")throw runtime_error("knife? normalization failed");
        if(t.normalizeAction("B door open").canonical()!="open B")throw runtime_error("object-first door normalization failed");
    }
    // 21. Full-width punctuation and field separators are first-class syntax.
    {
        Terminal t(Game({{"A","r"},{"B","b"},{"C","g"}},4));
        if(t.normalizeAction("＞B．roof").canonical()!="move B.roof")throw runtime_error("full-width move normalization failed");
        if(t.normalizeAction("aim｜gun｜B．in｜door").canonical()!="aim gun B.in door")throw runtime_error("field separator normalization failed");
        if(t.normalizeAction("＋knife").canonical()!="get knife")throw runtime_error("full-width acquire normalization failed");
    }
    // 22. Marked movement must be genuinely illegal; ordinary illegal syntax derives accidental intent.
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},4);g.phase=Phase::Standard;
        bool markedLegalRejected=false;try{g.deliberateMove("A",Game::roof("A"));}catch(const MarkedLegalError&){markedLegalRejected=true;}
        if(!markedLegalRejected||g.p("A").location!=Game::inside("A"))throw runtime_error("legal marked-move rejection failed");
        g.ordinaryMove("A",Game::roof("B"));
        if(!g.pendingViolation.active||g.pendingViolation.intent!=Intent::Accidental||g.p("A").location!=Game::roof("B"))throw runtime_error("accidental movement derivation failed");
        auto cb=g.exOfficioIfNeeded();
        if(!cb||cb->intent!=Intent::Accidental||g.p("A").location!=Game::inside("A")||g.p("A").violations!=1)throw runtime_error("accidental callback failed");
    }
    // 23. Both CALLBACK intents keep the violating action right spent and apply the submitted winner.
    {
        for(Intent intent:{Intent::Accidental,Intent::Deliberate}){
            Game g({{"A","r"},{"B","b"},{"C","g"}},4);g.phase=Phase::Standard;
            if(intent==Intent::Accidental)g.ordinaryMove("A","arena");else g.deliberateMove("A","arena");
            Terminal t(g);ostringstream captured;streambuf* old=cout.rdbuf(captured.rdbuf());bool winnerApplied=t.grant("C");cout.rdbuf(old);
            string output=captured.str();
            if(!winnerApplied||output.find("Submitted next-contest winner C remains applied.")==string::npos||output.find("Action right -> C.")==string::npos)
                throw runtime_error(intentName(intent)+" callback did not apply submitted winner");
        }
    }
    // 24. Normal door-line fire stops at the nearest occupied layer; AP hits every layer.
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},5);g.phase=Phase::Standard;g.p("A").location="arena";g.p("B").location=Game::outside("C");
        int gun=g.getGun("A").id;int normal=g.getBullet("A").id;int n1=g.getBullet("A").id;int n2=g.getBullet("A").id;int ap=g.combineAP("A",n1,n2).id;g.loadGun("A",gun,normal);g.loadGun("A",gun,ap);
        g.aim("A",gun,Game::inside("C"),"door");g.fireGun("A",gun,AmmoType::Normal);
        if(fabs(g.p("B").hp-4)>1e-9||fabs(g.p("C").hp-5)>1e-9||g.doors["C"]==DoorState::Destroyed)throw runtime_error("normal nearest door layer failed");
        g.aim("A",gun,Game::inside("C"),"door");g.fireGun("A",gun,AmmoType::AP);
        if(fabs(g.p("B").hp-3)>1e-9||fabs(g.p("C").hp-4)>1e-9||g.doors["C"]!=DoorState::Destroyed)throw runtime_error("AP ordered door penetration failed");
        int x1=g.getBullet("A").id,x2=g.getBullet("A").id;int ap2=g.combineAP("A",x1,x2).id;g.loadGun("A",gun,ap2);g.aim("A",gun,Game::inside("C"),"door");g.fireGun("A",gun,AmmoType::AP);
        if(fabs(g.p("B").hp-2)>1e-9||fabs(g.p("C").hp-3)>1e-9)throw runtime_error("AP destroyed-door line failed");
    }
    // 25. Window-line normal fire destroys only the intact window; AP crosses the destroyed window and hits inside.
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},5);g.phase=Phase::Standard;g.p("A").location="arena";
        int gun=g.getGun("A").id;int normal=g.getBullet("A").id;int n1=g.getBullet("A").id;int n2=g.getBullet("A").id;int ap=g.combineAP("A",n1,n2).id;g.loadGun("A",gun,normal);g.loadGun("A",gun,ap);
        g.aim("A",gun,Game::inside("B"),"window");g.fireGun("A",gun,AmmoType::Normal);
        if(g.windows["B"]!=WindowState::Destroyed||fabs(g.p("B").hp-5)>1e-9)throw runtime_error("normal window stop failed");
        g.aim("A",gun,Game::inside("B"),"window");g.fireGun("A",gun,AmmoType::AP);
        if(fabs(g.p("B").hp-4)>1e-9)throw runtime_error("AP destroyed-window line failed");
    }
    // 26. Direct structure shooting is rejected; structures are only entities inside declared lines.
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},4);g.phase=Phase::Standard;int gun=g.getGun("A").id;bool rejected=false;try{g.aimStructure("A",gun,"B","door");}catch(const RuleError&){rejected=true;}if(!rejected)throw runtime_error("direct structure fire was accepted");
    }
    // 27. Per-player defaults and pre-match absence are independent player fields.
    {
        vector<PlayerSeed> seeds={{"A","r",4,{false},true},{"B","b",4,{true},false},{"C","g",4,{true},true}};Game g(seeds);
        if(g.p("A").language.parameterDefaults||!g.p("B").absent||g.p("B").alive||!g.p("B").disqualified)throw runtime_error("player language/terms fields failed");
        Terminal t(g);ostringstream captured;streambuf* old=cout.rdbuf(captured.rdbuf());bool omitted=t.executeAction("A","get");bool explicitAction=t.executeAction("A","get knife");cout.rdbuf(old);if(omitted)throw runtime_error("disabled defaults accepted omission");if(!explicitAction)throw runtime_error("explicit parameter rejected with defaults off");
    }
    // 28. Help is specialized for the current player's parameter-default mode.
    {
        vector<PlayerSeed> seeds={{"A","r",4,{false},true},{"B","b",4,{true},true},{"C","g",4,{true},true}};
        Terminal explicitHelp{Game(seeds)};ostringstream strictOut;streambuf* old=cout.rdbuf(strictOut.rdbuf());explicitHelp.grant("A");explicitHelp.meta({"help"});cout.rdbuf(old);
        if(strictOut.str().find("parameter defaults=off") == string::npos||strictOut.str().find("Defaults enabled for the current player") != string::npos)
            throw runtime_error("defaults-off help specialization failed");
        Terminal defaultHelp{Game(seeds)};ostringstream autoOut;old=cout.rdbuf(autoOut.rdbuf());defaultHelp.grant("B");defaultHelp.meta({"help"});cout.rdbuf(old);
        if(autoOut.str().find("parameter defaults=on") == string::npos||autoOut.str().find("Defaults enabled for the current player") == string::npos)
            throw runtime_error("defaults-on help specialization failed");
        Terminal waitingHelp{Game(seeds)};ostringstream waitingOut;old=cout.rdbuf(waitingOut.rdbuf());waitingHelp.meta({"help"});cout.rdbuf(old);
        if(waitingOut.str().find("waiting for the next-contest winner") == string::npos||waitingOut.str().find("defaults=on players:  [B, C]") == string::npos||waitingOut.str().find("defaults=off players: [A]") == string::npos||waitingOut.str().find("Conditional shortcuts: only if the submitted winner has defaults=on") == string::npos)
            throw runtime_error("pre-winner help context failed");
    }
    // 29. Accidental structure violation is provisional; CALLBACK rolls it back and applies C.
    {
        Terminal t{Game({{"A","r"},{"B","b"},{"C","g"}},4)};ostringstream out;streambuf* old=cout.rdbuf(out.rdbuf());t.grant("A");bool consumed=t.executeAction("A","open B");
        if(!consumed||t.inspectGame().doors.at("B")!=DoorState::Open||!t.inspectGame().pendingViolation.active||t.inspectGame().pendingViolation.intent!=Intent::Accidental)throw runtime_error("accidental structure violation was not provisional");
        t.grant("C");cout.rdbuf(old);
        if(t.inspectGame().doors.at("B")!=DoorState::Closed||t.currentActionActor()!=optional<string>("C"))throw runtime_error("CALLBACK snapshot/winner application failed");
    }
    // 30. General cheat prefixes derive deliberate intent, but a legal marked action is rejected.
    {
        Terminal t{Game({{"A","r"},{"B","b"},{"C","g"}},4)};ostringstream out;streambuf* old=cout.rdbuf(out.rdbuf());t.grant("A");bool legalMarked=t.executeAction("A","cheat open A");bool illegalMarked=t.executeAction("A","cheat open B");cout.rdbuf(old);
        if(legalMarked||!illegalMarked||t.inspectGame().doors.at("A")!=DoorState::Closed||t.inspectGame().doors.at("B")!=DoorState::Open||t.inspectGame().pendingViolation.intent!=Intent::Deliberate)throw runtime_error("general cheat derivation/rejection failed");
    }
    // 31. Accused-wins C-class keeps only self-position and rolls back mixed HP effects.
    {
        Terminal t{Game({{"A","r"},{"B","b"},{"C","g"}},4)};ostringstream out;streambuf* old=cout.rdbuf(out.rdbuf());t.grant("A");t.executeAction("A","move t3");
        if(t.inspectGame().p("A").location!=Game::tower(3)||fabs(t.inspectGame().p("A").hp-4)>1e-9)throw runtime_error("provisional self-position effect failed");
        t.parseReportGlobal("rep B A");t.parseReportGlobal("contest");t.parseReportGlobal("point rock paper");t.parseReportGlobal("point rock rock");t.parseReportGlobal("point paper paper");cout.rdbuf(old);
        if(t.inspectGame().p("A").location!=Game::tower(3)||fabs(t.inspectGame().p("A").hp-4)>1e-9||t.inspectGame().p("A").violations!=1||fabs(t.inspectGame().p("B").hp-3.5)>1e-9)throw runtime_error("C-class self-position-only preservation failed");
    }
    // 32. Reporter win restores the complete snapshot, then applies the accidental penalty, with the right spent.
    {
        Terminal t{Game({{"A","r"},{"B","b"},{"C","g"}},4)};ostringstream out;streambuf* old=cout.rdbuf(out.rdbuf());t.grant("A");t.executeAction("A","open B");t.parseReportGlobal("rep B A");t.parseReportGlobal("admit");cout.rdbuf(old);
        if(t.inspectGame().doors.at("B")!=DoorState::Closed||fabs(t.inspectGame().p("A").hp-3)>1e-9||t.inspectGame().p("A").violations!=1||t.currentActionActor())throw runtime_error("Report full-snapshot rollback failed");
    }
    // 33. Malformed/player-disabled syntax remains an error; a well-formed rule violation is consumed.
    {
        vector<PlayerSeed> seeds={{"A","r",4,{false},true},{"B","b",4,{true},true},{"C","g",4,{true},true}};Terminal t{Game(seeds)};ostringstream out;streambuf* old=cout.rdbuf(out.rdbuf());t.grant("A");bool omitted=t.executeAction("A","get");bool malformed=t.executeAction("A","open B extra");bool violation=t.executeAction("A","open B");cout.rdbuf(old);
        if(omitted||malformed||!violation||!t.inspectGame().pendingViolation.active)throw runtime_error("command-error versus rule-violation boundary failed");
    }
    // 34. A V=2 violation is suspended for administrator DQ review; each decision is deterministic.
    {
        auto makeV2=[](){Game g({{"A","r"},{"B","b"},{"C","g"}},4);g.administratorDqReviewEnabled=true;g.phase=Phase::Standard;g.getGun("A");g.addViolation(g.p("A"));g.addViolation(g.p("A"));return g;};
        {
            Terminal t{makeV2()};istringstream input("A\nopen B\nconfirm\nself-test-admin\nquit\n");ostringstream out;streambuf* oldIn=cin.rdbuf(input.rdbuf());streambuf* oldOut=cout.rdbuf(out.rdbuf());t.run();cin.rdbuf(oldIn);cout.rdbuf(oldOut);
            if(t.inspectGame().p("A").alive||!t.inspectGame().p("A").disqualified||t.inspectGame().p("A").violations!=3||t.inspectGame().doors.at("B")!=DoorState::Closed||t.inspectGame().pendingViolation.active||t.inspectGame().pendingDqReview.active||out.str().find("ADMINISTRATOR DQ REVIEW REQUIRED")==string::npos)throw runtime_error("administrator-confirmed third-strike DQ failed");
        }
        {
            Terminal t{makeV2()};istringstream input("A\nopen B\nkeep\nself-test-admin\nC\nquit\n");ostringstream out;streambuf* oldIn=cin.rdbuf(input.rdbuf());streambuf* oldOut=cout.rdbuf(out.rdbuf());t.run();cin.rdbuf(oldIn);cout.rdbuf(oldOut);
            if(!t.inspectGame().p("A").alive||t.inspectGame().p("A").violations!=2||t.inspectGame().doors.at("B")!=DoorState::Open||t.inspectGame().pendingViolation.active||t.inspectGame().pendingDqReview.active||t.currentActionActor()!=optional<string>("C"))throw runtime_error("administrator keep-prior-step DQ override failed");
        }
        {
            Terminal t{makeV2()};istringstream input("A\nopen B\nretry\nself-test-admin\nopen A\nquit\n");ostringstream out;streambuf* oldIn=cin.rdbuf(input.rdbuf());streambuf* oldOut=cout.rdbuf(out.rdbuf());t.run();cin.rdbuf(oldIn);cout.rdbuf(oldOut);
            if(!t.inspectGame().p("A").alive||t.inspectGame().p("A").violations!=2||t.inspectGame().doors.at("B")!=DoorState::Closed||t.inspectGame().doors.at("A")!=DoorState::Open||t.inspectGame().turn!=2||t.currentActionActor())throw runtime_error("administrator retry-prior-step DQ override failed");
        }
        {
            Terminal t{makeV2()};istringstream input("A\nopen B\nconfirm\nwrong-password\nconfirm\nself-test-admin\nquit\n");ostringstream out;streambuf* oldIn=cin.rdbuf(input.rdbuf());streambuf* oldOut=cout.rdbuf(out.rdbuf());t.run();cin.rdbuf(oldIn);cout.rdbuf(oldOut);
            if(t.inspectGame().p("A").alive||!t.inspectGame().p("A").disqualified||out.str().find("Administrator authentication failed") == string::npos)throw runtime_error("administrator password did not protect DQ decision");
        }
    }
    // 35. Audit entries carry strict match/event/turn IDs and RFC3339-microsecond UTC timestamps.
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},4);g.log.setTurn(7);g.log.push_back("audit probe");const auto& e=g.log.entries().back();
        if(g.log.matchId().rfind("MATCH-",0)!=0||e.sequence!=1||e.eventId!=g.log.matchId()+"-EVT-00000001"||e.turn!=7||e.timestampUtc.size()!=27||e.timestampUtc[4]!='-'||e.timestampUtc[10]!='T'||e.timestampUtc[19]!='.'||e.timestampUtc.back()!='Z')throw runtime_error("strict audit identity/timestamp failed");
    }
    // 36. check(...) is read-only, severity-aware, and every input receives a strict operation record.
    {
        Terminal t{Game({{"A","r"},{"B","b"},{"C","g"}},4)};
        istringstream input("A\ncheck(open B)\ncheck(cheat open A)\ncheck(A -> open A)\nquit\n");ostringstream output;
        streambuf* oldIn=cin.rdbuf(input.rdbuf());streambuf* oldOut=cout.rdbuf(output.rdbuf());
        t.run();cin.rdbuf(oldIn);cout.rdbuf(oldOut);
        const auto& operations=t.inspectOperations();
        if(t.inspectGame().turn!=1||t.inspectGame().doors.at("A")!=DoorState::Closed||t.inspectGame().doors.at("B")!=DoorState::Closed||t.currentActionActor()!=optional<string>("A"))throw runtime_error("check mutated the live game");
        if(operations.size()!=5||operations[1].rawInput!="check(open B)"||operations[1].outcome!="violation_severity_2"||operations[1].actionRightConsumed||operations[2].outcome!="rejected_marked_legal"||operations[3].outcome!="legal")throw runtime_error("check outcome/audit classification failed");
        for(size_t i=0;i<operations.size();++i){
            const auto& op=operations[i];ostringstream expected;expected<<t.inspectGame().log.matchId()<<"-OP-"<<setw(8)<<setfill('0')<<(i+1);
            if(op.operationId!=expected.str()||op.receivedAtUtc.size()!=27||op.completedAtUtc.size()!=27||op.receivedAtUtc>=op.completedAtUtc||(i&&operations[i-1].completedAtUtc>=op.receivedAtUtc))throw runtime_error("strict operation identity/timestamp failed");
        }
        if(output.str().find("severity=2")==string::npos||output.str().find("REJECTED; severity=0")==string::npos||output.str().find("LEGAL; severity=0")==string::npos)throw runtime_error("check output failed");
    }
    // 37. OTMAP omissions are empty/defaulted, while detailed state and strict item IDs restore exactly.
    {
        auto minimal=parseScenarioCode("OTMAP/1\nplayer A\nplayer B\n");
        if(minimal.game.phase!=Phase::Standard||minimal.game.turn!=1||minimal.actionActor||minimal.game.p("A").team!="A"||minimal.game.p("A").hp!=4||minimal.game.p("A").location!=Game::inside("A")||!minimal.game.p("A").inventory.empty()||minimal.game.p("A").aim)throw runtime_error("OTMAP player defaults failed");
        for(const auto& [_,items]:minimal.game.ground)if(!items.empty())throw runtime_error("OTMAP omitted ground was not empty");
        auto detailed=parseScenarioCode("OTMAP/1\nplayer A team=red hp=3/5 loc=tower.3 s=1 m=2 v=1 defaults=off cult=2\nplayer B team=blue\ninventory A = gun#10[normal,ap] knife#11:flying\nground arena = bullet#20:ap\naim A #10 B.in via=door\ndoor B destroyed\nwindow A destroyed\nturn 9\naction-right A\n");
        const auto& a=detailed.game.p("A");if(detailed.game.turn!=9||detailed.actionActor!=optional<string>("A")||a.hp!=3||a.initialHp!=5||a.stun!=1||a.stunCap!=2||a.violations!=1||a.language.parameterDefaults||a.cultivationCount!=2||a.inventory.size()!=2||a.inventory[0].id!=10||a.inventory[0].loaded.size()!=2||!a.aim||a.aim->weaponId!=10||a.aim->target!=Game::inside("B")||a.aim->penetrate!="door"||detailed.game.doors.at("B")!=DoorState::Destroyed||detailed.game.windows.at("A")!=WindowState::Destroyed||detailed.game.ground.at("arena").front().id!=20)throw runtime_error("OTMAP detailed restoration failed");
    }
    // 38. Extensions have strict identity/verb registration and participate in both check and execution.
    {
        class BlessExtension final:public IActionExtension {
        public:
            ExtensionMetadata metadata() const override{return {"test.bless","Bless test","1.0.0",kExtensionApiVersion,10,{}};}
            vector<string> verbs() const override{return {"bless"};}
            ExtensionResult execute(Game& game,const string& actor,const ActionCommand&) const override{game.p(actor).hp+=1;game.log.push_back(actor+" receives extension blessing +1 HP.");return {ExtensionStatus::Applied,"bless applied"};}
        };
        auto registry=make_shared<ExtensionRegistry>();registry->registerExtension(make_shared<BlessExtension>());bool duplicateRejected=false;try{registry->registerExtension(make_shared<BlessExtension>());}catch(const RuleError&){duplicateRejected=true;}if(!duplicateRejected)throw runtime_error("duplicate extension identity was accepted");
        class AliasExtension final:public IActionExtension {
        public:
            ExtensionMetadata metadata() const override{return {"test.alias","Alias collision test","1.0.0",kExtensionApiVersion,20,{}};}
            vector<string> verbs() const override{return {"mv"};}
            ExtensionResult execute(Game&,const string&,const ActionCommand&) const override{return {};}
        };
        bool aliasRejected=false;try{registry->registerExtension(make_shared<AliasExtension>());}catch(const RuleError&){aliasRejected=true;}if(!aliasRejected||registry->handles("mv"))throw runtime_error("built-in parser alias was accepted by extension registry");
        class RelativeAliasExtension final:public IActionExtension {
        public:
            ExtensionMetadata metadata() const override{return {"test.relative-alias","Relative alias collision test","1.0.0",kExtensionApiVersion,20,{}};}
            vector<string> verbs() const override{return {"up"};}
            ExtensionResult execute(Game&,const string&,const ActionCommand&) const override{return {};}
        };
        bool relativeAliasRejected=false;try{registry->registerExtension(make_shared<RelativeAliasExtension>());}catch(const RuleError&){relativeAliasRejected=true;}if(!relativeAliasRejected||registry->handles("up"))throw runtime_error("relative movement keyword was accepted by extension registry");
        Terminal terminal{Game({{"A","r"},{"B","b"},{"C","g"}},4),nullopt,registry};istringstream input("A\ncheck(bless)\nbless\nquit\n");ostringstream output;streambuf* oldIn=cin.rdbuf(input.rdbuf());streambuf* oldOut=cout.rdbuf(output.rdbuf());terminal.run();cin.rdbuf(oldIn);cout.rdbuf(oldOut);
        if(fabs(terminal.inspectGame().p("A").hp-5)>1e-9||terminal.inspectGame().turn!=2||terminal.inspectOperations().size()!=4||terminal.inspectOperations()[1].outcome!="legal"||terminal.inspectOperations()[1].actionRightConsumed||terminal.inspectOperations()[2].outcome!="accepted"||!terminal.inspectOperations()[2].actionRightConsumed)throw runtime_error("extension check/execution integration failed");
    }
    // 39. Tower floor 1 has distinct inside/outside nodes and asymmetric descent.
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},4);g.phase=Phase::Standard;
        if(Game::tower(1)==Game::towerOutside()||!g.canMove(Game::towerOutside(),Game::tower(1))||!g.canMove(Game::tower(1),Game::tower(2))||g.canMove(Game::towerOutside(),Game::tower(2))||g.canMove("arena",Game::tower(1)))
            throw runtime_error("tower.1 inside/outside topology failed");
        if(g.canMove(Game::tower(2),Game::towerOutside())||!g.canJump(Game::tower(2),Game::towerOutside()))throw runtime_error("tower.2 no-damage outside jump topology failed");
        g.p("A").location=Game::tower(2);double hp=g.p("A").hp;g.jump("A",Game::towerOutside());
        if(g.p("A").location!=Game::towerOutside()||fabs(g.p("A").hp-hp)>1e-9)throw runtime_error("tower.2 outside jump damaged or mislocated actor");
    }
    // 40. Relative movement is actor-scoped; marked legal relative actions are atomically rejected.
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},4);g.phase=Phase::Standard;g.p("A").location=Game::towerOutside();Terminal t{g,"A"};ostringstream out;streambuf* old=cout.rdbuf(out.rdbuf());
        if(t.normalizeAction("up").canonical()!="move up"||!t.executeAction("A","in")||t.inspectGame().p("A").location!=Game::tower(1)||!t.executeAction("A","up")||t.inspectGame().p("A").location!=Game::tower(2))throw runtime_error("relative tower in/up failed");
        bool markedLegal=t.executeAction("A","cheat down");
        if(markedLegal||t.inspectGame().p("A").location!=Game::tower(2)||t.inspectGame().pendingViolation.active)throw runtime_error("marked legal relative movement was not rejected atomically");
        if(!t.executeAction("A","down")||t.inspectGame().p("A").location!=Game::tower(1)||!t.executeAction("A","out")||t.inspectGame().p("A").location!=Game::towerOutside())throw runtime_error("relative tower down/out failed");
        cout.rdbuf(old);
    }
    // 41. cheat cannot manufacture illegality around otherwise legal item or structure actions.
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},4);g.phase=Phase::Standard;Terminal t{g,"A"};ostringstream out;streambuf* old=cout.rdbuf(out.rdbuf());
        bool markedGet=t.executeAction("A","cheat get knife");bool markedOpen=t.executeAction("A","cheat open A");cout.rdbuf(old);
        if(markedGet||markedOpen||!t.inspectGame().p("A").inventory.empty()||t.inspectGame().doors.at("A")!=DoorState::Closed||t.inspectGame().pendingViolation.active)throw runtime_error("cheat accepted an otherwise legal non-movement action");
    }
    // 42. Extension gates/execution classify the unmarked base action, so plugins cannot make cheat self-justifying.
    {
        class MarkerTrap final:public IActionExtension {
        public:
            ExtensionMetadata metadata() const override{return {"test.marker-trap","Marker trap","1.0.0",kExtensionApiVersion,10,{}};}
            vector<string> verbs() const override{return {"probe"};}
            bool violationTolerant(const string&) const override{return true;}
            optional<ExtensionResult> beforeAction(const Game&,const string&,const ActionCommand& command) const override{if(command.deliberate)return ExtensionResult{ExtensionStatus::RuleError,"marker-dependent rejection"};return nullopt;}
            ExtensionResult execute(Game& game,const string& actor,const ActionCommand& command) const override{if(command.deliberate)return {ExtensionStatus::RuleError,"marker-dependent execution rejection"};game.p(actor).hp+=1;return {ExtensionStatus::Applied,"base action legal"};}
            bool applyIllegalEffect(Game& game,const string& actor,const ActionCommand& command,const string&) const override{if(!command.deliberate)return false;game.p(actor).hp+=10;return true;}
        };
        auto registry=make_shared<ExtensionRegistry>();registry->registerExtension(make_shared<MarkerTrap>());Terminal t{Game({{"A","r"},{"B","b"},{"C","g"}},4),"A",registry};ostringstream out;streambuf* old=cout.rdbuf(out.rdbuf());bool accepted=t.executeAction("A","cheat probe");cout.rdbuf(old);
        if(accepted||fabs(t.inspectGame().p("A").hp-4)>1e-9||t.inspectGame().pendingViolation.active)throw runtime_error("extension manufactured illegality from deliberate marker");
    }
    // 43. Jump edges require jump; a move spelling is an error, never a Reportable violation.
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},4);g.phase=Phase::Standard;g.p("A").location=Game::tower(2);Terminal t{g,"A"};ostringstream out;streambuf* old=cout.rdbuf(out.rdbuf());
        bool moveConsumed=t.executeAction("A","move t1.out");bool markedMoveConsumed=t.executeAction("A","cheat move t1.out");bool jumpConsumed=t.executeAction("A","jump t1.out");cout.rdbuf(old);
        if(moveConsumed||markedMoveConsumed||!jumpConsumed||t.inspectGame().p("A").location!=Game::towerOutside()||t.inspectGame().pendingViolation.active||out.str().find("jump-only edge") == string::npos)throw runtime_error("jump/move action-type boundary failed");
    }
    // 44. Dog capability state is internal until the owner explicitly queries it.
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},4);g.phase=Phase::Standard;g.p("B").location=Game::outside("A");Terminal t{g};ostringstream out;streambuf* old=cout.rdbuf(out.rdbuf());t.grant("B");t.executeAction("B","open A");t.grant("A");string unsolicited=out.str();out.str("");out.clear();t.meta({"query","dog"});string queried=out.str();out.str("");out.clear();t.meta({"state"});string state=out.str();cout.rdbuf(old);
        if(!t.inspectGame().dogWindow.active||unsolicited.find("armed")!=string::npos||unsolicited.find("Dog reaction is available")!=string::npos||queried.find("available") == string::npos||state.find("dog-window")!=string::npos)throw runtime_error("dog capability leaked without explicit query");
        Terminal unavailable{Game({{"A","r"},{"B","b"},{"C","g"}},4),"A"};ostringstream unavailableOut;old=cout.rdbuf(unavailableOut.rdbuf());bool consumed=unavailable.executeAction("A","dog");cout.rdbuf(old);
        if(consumed||unavailable.inspectGame().pendingViolation.active||unavailableOut.str().find("dog is not currently executable")==string::npos)throw runtime_error("unavailable Dog was not an ordinary error");
    }
    // 45. The administrator DQ setting governs whether the legacy automatic path is used.
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},4);g.phase=Phase::Standard;g.addViolation(g.p("A"));g.addViolation(g.p("A"));Terminal t{g};ostringstream out;streambuf* old=cout.rdbuf(out.rdbuf());t.grant("A");bool consumed=t.executeAction("A","open B");cout.rdbuf(old);
        if(!consumed||t.inspectGame().p("A").alive||!t.inspectGame().p("A").disqualified||t.inspectGame().p("A").violations!=3||t.inspectGame().pendingDqReview.active||out.str().find("AUTOMATIC THIRD-STRIKE DQ")==string::npos)throw runtime_error("disabled administrator DQ review did not retain automatic path");
    }
    // 46. Dog grants exactly one hidden, next-own-action fly entitlement.
    {
        Game g({{"A","r"},{"B","b"},{"C","g"}},4);g.phase=Phase::Standard;g.p("B").location=Game::outside("A");Terminal t{g};istringstream input("B\nopen A\nA\ndog\nA\nquery fly\nfly church\nquit\n");ostringstream out;streambuf* oldIn=cin.rdbuf(input.rdbuf());streambuf* oldOut=cout.rdbuf(out.rdbuf());t.run();cin.rdbuf(oldIn);cout.rdbuf(oldOut);
        if(t.inspectGame().p("A").location!="church"||t.inspectGame().flyWindow.active||out.str().find("QUERY fly: available.")==string::npos||out.str().find("fly window armed")!=string::npos)throw runtime_error("dog-to-fly entitlement flow failed");
        for(const auto& event:t.inspectGame().log.entries())if(event.message.find("window armed")!=string::npos||event.message.find("window expired")!=string::npos)throw runtime_error("Dog/Fly eligibility leaked into the event log");
        Game direct({{"A","r"},{"B","b"},{"C","g"}},4);direct.phase=Phase::Standard;Terminal invalid{direct,"A"};ostringstream invalidOut;streambuf* directOld=cout.rdbuf(invalidOut.rdbuf());bool accepted=invalid.executeAction("A","fly church");cout.rdbuf(directOld);
        if(accepted||invalid.inspectGame().pendingViolation.active||invalidOut.str().find("not currently executable")==string::npos)throw runtime_error("unarmed fly was not an ordinary error");
        auto scenario=parseScenarioCode("OTMAP/1\nplayer A team=red loc=church\nplayer B team=blue\nfly-window owner=A\ndq-review on\naction-right A\n");
        if(!scenario.game.flyWindow.active||scenario.game.flyWindow.owner!="A"||!scenario.game.administratorDqReviewEnabled)throw runtime_error("OTMAP fly/DQ review restoration failed");
    }
    // 47. Pre-match term refusal receives the same enabled administrator choices.
    {
        auto collect=[&](const string& script,bool review){
            vector<PlayerSeed> roster={{"A","r",4,{true},true},{"B","b",4,{true},true}};
            istringstream input(script);ostringstream output;streambuf* oldIn=cin.rdbuf(input.rdbuf());streambuf* oldOut=cout.rdbuf(output.rdbuf());collectTerms(roster,review);cin.rdbuf(oldIn);cout.rdbuf(oldOut);return roster;
        };
        auto confirmed=collect("no\nconfirm\nself-test-admin\nAGREE\n",true);Game confirmedGame(confirmed);
        if(confirmed[0].termsAccepted||confirmed[0].termsAdminOverride||confirmedGame.p("A").alive||!confirmedGame.p("A").absent)throw runtime_error("pre-match administrator confirm DQ failed");
        auto kept=collect("no\nkeep\nself-test-admin\nAGREE\n",true);Game keptGame(kept);
        if(kept[0].termsAccepted||!kept[0].termsAdminOverride||!keptGame.p("A").alive||keptGame.p("A").absent)throw runtime_error("pre-match administrator keep override failed");
        auto retried=collect("no\nretry\nself-test-admin\nAGREE\nAGREE\n",true);Game retriedGame(retried);
        if(!retried[0].termsAccepted||retried[0].termsAdminOverride||!retriedGame.p("A").alive)throw runtime_error("pre-match administrator retry failed");
        auto automatic=collect("no\nAGREE\n",false);Game automaticGame(automatic);
        if(automatic[0].termsAccepted||automatic[0].termsAdminOverride||automaticGame.p("A").alive||!automaticGame.p("A").absent)throw runtime_error("pre-match automatic DQ policy failed");
    }
    // 48. Administrator review is interruptible, password-gated, and user sessions save history.
    {
        Terminal review{Game({{"A","r"},{"B","b"},{"C","g"}},4)};istringstream input("admin review\nself-test-admin\naudit\nresume\nquit\n");ostringstream out;streambuf* oldIn=cin.rdbuf(input.rdbuf());streambuf* oldOut=cout.rdbuf(out.rdbuf());review.run();cin.rdbuf(oldIn);cout.rdbuf(oldOut);
        bool auditRecorded=false;for(const auto& operation:review.inspectOperations())if(operation.promptContext=="town/admin/review"&&operation.outcome=="full_audit")auditRecorded=true;
        if(!auditRecorded||out.str().find("COMPLETE AUDIT LOG")==string::npos||out.str().find("self-test-admin")!=string::npos)throw runtime_error("administrator review authentication/audit isolation failed");
        filesystem::path root=filesystem::temp_directory_path()/("our-town-history-test-"+to_string(chrono::steady_clock::now().time_since_epoch().count()));
        Terminal history{Game({{"A","r"},{"B","b"},{"C","g"}},4),nullopt,{},UserSession{"history-test",root}};istringstream historyInput("history\nquit\n");ostringstream historyOut;oldIn=cin.rdbuf(historyInput.rdbuf());oldOut=cout.rdbuf(historyOut.rdbuf());history.run();cin.rdbuf(oldIn);cout.rdbuf(oldOut);
        bool saved=false;error_code ec;filesystem::path directory=root/"history-test";for(const auto& entry:filesystem::directory_iterator(directory,ec))if(entry.path().extension()==".jsonl")saved=true;
        if(ec||!saved||historyOut.str().find("User history saved:")==string::npos)throw runtime_error("authenticated user history was not saved");
    }
    // A terminal transcript exercises the real two-stage and one-line inputs.
    auto play=[](Game g,const string& script){
        Terminal t{std::move(g)};
        istringstream input(script);
        ostringstream output;
        auto* in=cin.rdbuf(input.rdbuf());
        auto* out=cout.rdbuf(output.rdbuf());
        try{t.run();}catch(...){cin.rdbuf(in);cout.rdbuf(out);throw;}
        cin.rdbuf(in);cout.rdbuf(out);
        return t;
    };
    auto match=[](){return Game({{"A","r"},{"B","b"},{"C","g"}},4);};
    // 49. A closed or locked destination intercepts a legal walk. Marking it
    // cannot turn the very same request into a teleport.
    for(auto state:{DoorState::Closed,DoorState::Locked}){
        auto g=match();g.openDoor("A","A");g.doors["B"]=state;
        auto t=play(g,"A\ncheck(move B.in)\ncheat move B.in\nmove B.in\n");
        if(t.inspectOperations().at(1).outcome!="legal"||t.inspectOperations().at(2).outcome!="rejected_marked_legal"||
            t.inspectGame().pendingViolation.active||t.inspectGame().p("A").location!=Game::outside("B"))
            throw runtime_error("intercepted walk / marked legality mismatch");
    }
    // 50. A spent reaction must not leak into a later contest, even on CALLBACK.
    for(string act:{"A -> get knife\n","A\nget knife\n","A -> move t3\n"}){
        auto g=match();g.p("B").location=Game::outside("A");
        auto t=play(g,"B -> open A\n"+act+"A\ndog\n");
        if(t.inspectGame().dogWindow.active||t.inspectGame().flyWindow.active||
           t.currentActionActor()!=optional<string>("A"))throw runtime_error("Dog survived a spent action");
    }
    // 51. The accused can preserve position only, never the cancellation of Aim.
    {
        auto g=match();g.p("A").location="arena";
        int gun=g.getGun("A").id;g.aim("A",gun,"church");
        auto t=play(g,"A -> move t3\nrep B A\ncontest\n(r|p)\n(r|r)\n(r|r)\n");
        const auto& a=t.inspectGame().p("A");
        if(!a.aim||a.aim->weaponId!=gun||a.lastOwnAction!="aim"||a.location!=Game::tower(3)||a.violations!=1)
            throw runtime_error("C-class failed to restore non-position state");
    }
    auto fatal=[](){
        Game g({{"A","r"},{"B","b"}},1);
        g.phase=Phase::Standard;
        g.p("B").location=g.p("A").location;
        g.getKnife("A");g.p("A").stun=1;
        return g;
    };
    // 52. Provisional death cannot silence the last opponent or decide victory.
    {
        auto t=play(fatal(),"A -> knife #2\nrep B A\nadmit\n");
        const Game& g=t.inspectGame();
        if(!g.p("B").alive||g.p("A").alive||g.winnerTeam()!=optional<string>("b")||g.p("A").violations!=1)
            throw runtime_error("provisional casualty could not report");
    }
    // 53. The same casualty can win the following contest after correction.
    {
        auto t=play(fatal(),"A -> knife #2\nB\n");
        const Game& g=t.inspectGame();
        if(!g.p("B").alive||g.p("A").violations!=1||t.currentActionActor()!=optional<string>("B"))
            throw runtime_error("provisional casualty could not win following contest");
    }
    // 54. A false report penalty against a third party survives correction.
    {
        auto t=play(match(),"A -> open B\nrep B C\nC\n");
        if(t.inspectGame().p("B").hp!=3.5||t.inspectGame().doors.at("B")!=DoorState::Closed)
            throw runtime_error("false report rolled back with independent action");
    }
    // 55. A second shot follows the original location, not its former occupant.
    {
        auto g=match();g.p("A").location="arena";g.p("B").location="church";
        int gun=g.getGun("A").id;
        for(int i=0;i<2;i++){int b=g.getBullet("A").id;g.loadGun("A",gun,b);}
        g.aim("A",gun,"church");g.fireGun("A",gun,AmmoType::Normal);
        g.move("B",Game::towerOutside());g.fireGun("A",gun,AmmoType::Normal);
        if(g.p("B").hp!=3||!g.p("A").aim||!g.item(g.p("A"),gun).loaded.empty())
            throw runtime_error("second shot did not keep its original location");
    }
    // 56. Unresolved IDs, stray arguments and separator-only input are not actions.
    {
        auto t=play(match(),"|\nA\n,\nknife #999\nwake extra\npickup extra\nget gun\n");
        if(t.inspectGame().turn!=2||t.inspectGame().pendingViolation.active||t.inspectGame().p("A").inventory.size()!=1)
            throw runtime_error("invalid token consumed the action right");
    }
    // 57. No stale Aim after the weapon changes owner or a knife user loads a gun.
    {
        auto g=match();g.p("A").location="arena";g.p("B").location="arena";
        int gun=g.getGun("A").id,knife=g.getKnife("A").id,b=g.getBullet("A").id;
        g.convertKnife("A",knife);g.aim("A",knife,"church");g.loadGun("A",gun,b);
        if(g.p("A").aim)throw runtime_error("knife Aim survived loading a gun");
        g.aim("A",gun,"church");g.steal("B","A",gun);
        if(g.p("A").aim)throw runtime_error("Aim survived loss of weapon");
    }
    // 58. Load only preserves the sight line of the exact gun being loaded.
    {
        auto g=match();g.p("A").location="arena";
        const int gun=g.getGun("A").id, other=g.getGun("A").id;
        const int first=g.getBullet("A").id, second=g.getBullet("A").id;
        g.aim("A",gun,"church");
        g.loadGun("A",gun,first);
        if(!g.p("A").aim||g.p("A").aim->weaponId!=gun)
            throw runtime_error("loading the aimed gun cancelled Aim");
        g.loadGun("A",other,second);
        if(g.p("A").aim)throw runtime_error("Aim survived loading another gun");
    }
    // 59. B's mistake must not protect A from C's timely report.
    {
        auto t=play(match(),"A -> open B\nrep B C\nrep C A\nadmit\n");
        const auto& g=t.inspectGame();
        if(g.p("B").hp!=3.5||g.p("A").hp!=3||g.p("A").violations!=1||
           t.currentActionActor()||g.turn!=2||g.doors.at("B")!=DoorState::Closed)
            throw runtime_error("false report interfered with a later valid report");
    }
    // 60. The opener may be an ally. Only the owner can react.
    {
        Game g({{"A","r"},{"B","r"},{"C","b"}},4);
        g.p("B").location=Game::outside("A");
        g.openDoor("B","A");
        if(!g.dogWindow.active)throw runtime_error("teammate failed to trigger Dog");
        g.dog("A");
        if(g.p("B").location!=Game::inside("A")||g.p("A").location!=Game::outside("A")||
           g.doors.at("A")!=DoorState::Closed||!g.flyWindow.active)
            throw runtime_error("teammate Dog did not swap and close");
    }
    // 61. An approach stops outside. A second attempt crosses provisionally.
    for(auto door:{DoorState::Closed,DoorState::Locked}){
        auto g=match();g.doors["B"]=door;g.p("A").location="arena";
        g.ordinaryMove("A",Game::inside("B"));
        if(g.pendingViolation.active||g.p("A").location!=Game::outside("B"))
            throw runtime_error("approach to a shut door failed");
        auto t=play(g,"A -> in\nC\n");
        if(t.inspectGame().p("A").location!=Game::outside("B")||t.inspectGame().p("A").violations!=1||
           t.currentActionActor()!=optional<string>("C"))throw runtime_error("door CALLBACK failed");
        g.ordinaryMove("A",Game::inside("B"));
        if(!g.pendingViolation.active||g.p("A").location!=Game::inside("B"))
            throw runtime_error("door crossing was not provisional");
        g.report("B","A");g.answerReport("admit");
        if(g.p("A").location!=Game::outside("B")||g.p("A").hp!=3||g.doors.at("B")!=door)
            throw runtime_error("door Report failed");
    }
    // 62. Choice after two consecutive personal acquisitions, not bag size.
    {
        auto t=play(match(),"A -> get knife\nB -> get gun\nA -> get knife\nA -> get knife normal\nA -> get knife flying\nA -> open A\nA -> get knife\n");
        const auto& p=t.inspectGame().p("A");
        if(p.inventory.size()!=5||p.knifeRun!=1)throw runtime_error("knife run length");
        for(int i=0;i<5;i++)if(p.inventory[i].knifeMode!=(i%2?KnifeMode::Flying:KnifeMode::Normal))
            throw runtime_error("knife run choice or reset");
    }
    // 63. A rejected declaration and a rolled-back turn both preserve the reward.
    {
        auto t=play(match(),"A -> get knife\nA -> get knife\nA -> open B\nA -> get knife flying\n");
        const auto& p=t.inspectGame().p("A");
        if(p.inventory.size()!=3||p.inventory.back().knifeMode!=KnifeMode::Flying||p.violations!=1)
            throw runtime_error("knife reward lost across rollback");
        auto strict=match();strict.p("A").language.parameterDefaults=false;
        auto u=play(strict,"A -> get knife\nA -> get knife\nA -> get knife\nget knife normal\n");
        if(u.inspectGame().p("A").inventory.size()!=3||u.inspectGame().turn!=4)
            throw runtime_error("explicit reward choice consumed a second right");
    }
    // 64. Self-report neither costs HP nor seals a valid third-party case.
    {
        auto t=play(match(),"A -> open B\nrep A A\nrep B A\nadmit\n");
        const auto& g=t.inspectGame();
        if(g.p("A").hp!=3||g.p("A").violations!=1||g.reportCase.active||g.p("B").hp!=4||
           t.currentActionActor())throw runtime_error("self-report changed adjudication");
    }
    // 65. A contest irrevocably raises the stakes even if the accused quits.
    for(const string& response:vector<string>{"contest\npoint r s","contest\nadmit\nforfeit"}){
        auto t=play(match(),"A -> open B\nrep B A\n"+response+"\n");
        const auto& g=t.inspectGame();
        if(g.p("A").hp!=1.5||g.p("A").violations!=1||t.currentActionActor()||
           g.reportCase.active||g.doors.at("B")!=DoorState::Closed)
            throw runtime_error("a contested case was downgraded");
    }
    // 66. An accidental case must receive a response first. No free RPS probe.
    {
        auto t=play(match(),"A -> open B\nrep B A\npoint r s\nforfeit\n");
        const auto& c=t.inspectGame().reportCase;
        if(!c.active||c.rounds||c.intent!=Intent::Accidental)throw runtime_error("missing response accepted");
    }
    // 67. A declared deliberate violation has no admission option.
    {
        auto t=play(match(),"A -> cheat open B\nrep B A\nadmit\nforfeit\n");
        const auto& g=t.inspectGame();
        if(g.p("A").hp!=1.5||g.p("A").violations!=1||t.currentActionActor()||
           g.reportCase.active||g.doors.at("B")!=DoorState::Closed)throw runtime_error("forfeit penalty");
    }
    // 68. Same illegal declaration has different stakes and no free retry.
    for(const string& cmd:vector<string>{"A -> open B\nC\n","A -> cheat open B\nC\n",
             "A -> open B\nrep B A\ncontest\npoint r p\npoint r r\npoint s s\n"}){
        auto t=play(match(),cmd);
        const auto& g=t.inspectGame();
        bool ordinary=cmd=="A -> open B\nC\n";
        if(g.doors.at("B")!=(ordinary?DoorState::Closed:DoorState::Open)||g.p("A").violations!=1||
           g.p("A").hp!=4||g.turn!=2)throw runtime_error("deliberate environment benefit");
    }
    // 69. Direct and collateral damage is provisional even with a successful defense.
    for(const string& ending:vector<string>{"B\n","rep B A\npoint r p\npoint r r\npoint p p\n"}){
        auto g=match();g.p("B").location=g.p("C").location=g.p("A").location;
        g.getKnife("A");g.p("A").stun=1;
        auto t=play(g,"A -> cheat knife #2\n"+ending);
        const auto& final=t.inspectGame();
        if(final.p("B").hp!=(ending=="B\n"?4:3.5)||final.p("C").hp!=4||final.p("A").violations!=1)
            throw runtime_error("harm survived deliberate settlement");
    }
    // 70. A teammate cannot rush a case into a friendly adjudication.
    for(const string& answer:vector<string>{"claim C","pass"}){
        auto g=match();g.p("B").team=g.p("A").team;
        auto t=play(g,"A -> move church\nrep B A\nadmit\nclaim A\n"+answer+"\ncontest\npoint r p\npoint r r\npoint r r\n");
        const auto& final=t.inspectGame();
        if(final.reportCase.active||final.p("A").location!="church"||
           final.p("B").hp!=(answer=="pass"?3.5:4)||final.p("C").hp!=(answer=="pass"?4:3.5))
            throw runtime_error("wrong claimant was charged");
    }
    // 71. Four ordinary actions. Other players may act between the prayers.
    {
        auto g=match();g.p("A").location="church";g.doors["C"]=DoorState::Locked;
        auto t=play(g,"A -> kneel\nA -> pray\nB -> get knife\nA -> pray\nA -> pray peace\n");
        const auto& end=t.inspectGame();
        if(end.turn!=6||end.peaceUntil-end.turn+1!=15||end.p("A").prayer||
           end.doors.at("C")!=DoorState::Open||end.p("A").violations)
            throw runtime_error("legal prayer progression or duration");
    }
    // 72. A remote declaration may change the whole town, then lose on claim.
    {
        auto g=match();g.p("B").team=g.p("A").team;g.doors["B"]=DoorState::Locked;
        auto t=play(g,"A -> cheat pray peace\nrep B A\nclaim C\nforfeit\n");
        const auto& end=t.inspectGame();
        if(end.peaceActive()||end.doors.at("B")!=DoorState::Locked||
           end.p("A").hp!=1.5||end.p("A").violations!=1||end.turn!=2||t.currentActionActor())
            throw runtime_error("forfeit left a remote prayer active");
    }
    // 73. Rain and its position changes roll back together.
    {
        auto g=match();g.p("B").location=Game::tower(3);g.p("C").location=Game::roof("A");
        auto t=play(g,"A -> pray rain\nrep B A\nadmit\n");
        const auto& end=t.inspectGame();
        if(end.rainActive()||end.p("B").location!=Game::tower(3)||
           end.p("C").location!=Game::roof("A")||end.p("A").hp!=3||t.currentActionActor())
            throw runtime_error("rain rollback failed");
    }
    // 74. A successful defense preserves the spell, without spending RPS turns.
    {
        auto g=match();g.p("B").location=Game::tower(3);g.p("C").location=Game::roof("A");
        auto t=play(g,"A -> pray rain\nrep B A\ncontest\npoint r p\npoint r r\npoint s s\n");
        auto end=t.inspectGame();
        if(!end.rainActive()||end.p("B").location!=Game::tower(2)||end.p("B").hp!=3.5||
           end.p("C").location!=Game::inside("A")||end.p("C").hp!=4||end.rainUntil-end.turn+1!=10||
           end.canMove(Game::inside("B"),Game::roof("B")))throw runtime_error("rain effect or timing");
        end.turn=end.rainUntil;
        if(end.canMove(Game::tower(2),Game::tower(3)))throw runtime_error("rain expired early");
        ++end.turn;
        if(!end.canMove(Game::tower(2),Game::tower(3)))throw runtime_error("rain did not expire");
    }
    // 75. Peace neither repairs destroyed doors nor enables a permanent pickup.
    {
        auto g=match();g.p("B").location=Game::tower(3);g.doors["C"]=DoorState::Destroyed;
        auto t=play(g,"A -> cheat pray peace\nB -> pickup\nC\n");
        const auto& end=t.inspectGame();
        if(!end.peaceActive()||end.doors.at("C")!=DoorState::Destroyed||
           !end.p("B").inventory.empty()||end.ground.at(Game::tower(3)).size()!=1||
           end.p("B").violations!=1)throw runtime_error("peace pickup or destroyed door");
    }
    // 76. Filing liability never transfers with the right to contest.
    for(const string& choice:vector<string>{"claim B","pass"}){
        auto g=match();g.p("C").team=g.p("A").team;
        auto t=play(g,"B -> open A\nrep C A\n"+choice+"\nrep A B\nadmit\n");
        const auto& end=t.inspectGame();
        if(end.p("C").hp!=3.5||end.p("B").hp!=3||end.p("A").hp!=4||
           end.p("B").violations!=1||end.doors.at("A")!=DoorState::Closed)
            throw runtime_error("false filing penalty escaped or hit the claimant");
    }
    // 77. Stun is harm. The pull and the stun must roll back together.
    for(const string& finish:vector<string>{"C\n","rep C A\npoint r p\npoint r r\npoint r r\n"}){
        auto g=match();g.p("B").stun=3;g.p("B").stunCap=2;
        auto t=play(g,"A -> cheat pull B\n"+finish);
        const auto& b=t.inspectGame().p("B");
        if(b.stun!=3||b.stunCap!=2||b.location!=Game::inside("B"))
            throw runtime_error("indirect stun harm survived");
    }
    // 78. Theft alone can persist, but it cannot leave an aim on a lost weapon.
    {
        auto g=match();g.p("B").location="arena";
        int gun=g.getGun("B").id;g.aim("B",gun,"church");
        auto t=play(g,"A -> cheat steal B #2\nC\n");
        const auto& end=t.inspectGame();
        if(end.p("A").inventory.size()!=1||!end.p("B").inventory.empty()||end.p("B").aim)
            throw runtime_error("non-harmful theft or aim ownership");
    }
    cout<<"ALL SELF-TESTS PASSED (78 rule groups)\n";

}

} // namespace ot
