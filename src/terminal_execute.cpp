#include "ot/terminal.h"
namespace ot {

bool Terminal::forceViolationEffect(const string& actor,const ActionCommand& command){
        if(extensions&&extensions->handles(command.verb)){try{ActionCommand base=command;base.deliberate=false;return extensions->applyIllegalEffect(game,actor,base,"extension rule rejection");}catch(...){return false;}}
        Game start=game;
        try{
            string c=command.verb;vector<string> parts={c};parts.insert(parts.end(),command.args.begin(),command.args.end());
            Player& q=game.p(actor);
            auto begin=[&](const string& action){game.breakAimUnlessCompatible(q,action);};
            auto finish=[&](const string& action){game.finishAction(q,action);};
            if(c=="move"){
                if(parts.size()!=2)return false;
                string dst=resolveMovementTarget(actor,parts[1]);
                if(q.location==dst)return false;
                q.location=dst;finish("move");return true;
            }
            if(c=="open"||c=="close"||c=="lock"){
                string h=parts.size()==2?resolveHouse(parts[1]):adjacentHouse(actor);begin(c);
                game.doors[h]=c=="open"?DoorState::Open:c=="close"?DoorState::Closed:DoorState::Locked;
                game.log.push_back(actor+" provisionally forces "+h+".door -> "+doorName(game.doors[h])+".");finish(c);return true;
            }
            if(c=="wake"){
                if(q.stun<=0)return false;
                q.stun--;q.knifeRun=0;q.lastOwnAction="wake";game.log.push_back(actor+" provisionally forces wake -> S="+to_string(q.stun)+".");return true;
            }
            if(c=="get"){
                string x=parts.size()>1?lower(parts[1]):"knife";begin("get");Item item;
                if(x=="knife"||x=="k"){item=game.makeItem(ItemKind::Knife);item.knifeMode=q.nextKnife(parts.size()==3?optional<KnifeMode>(parseKnifeMode(parts[2])):nullopt);q.inventory.push_back(item);finish("get_knife");}
                else if(x=="gun"||x=="g"){q.inventory.push_back(game.makeItem(ItemKind::Gun));finish("get_gun");}
                else if(x=="bullet"||x=="ammo"||x=="b"){q.inventory.push_back(game.makeItem(ItemKind::Bullet));finish("get_bullet");}
                else return false;
                game.log.push_back(actor+" provisionally forces acquisition of "+q.inventory.back().label()+".");return true;
            }
            if(c=="convert"){
                string s=parts.size()==2?parts[1]:"knife";int id=resolveItem(actor,s,ItemKind::Knife);begin("convert");Item& k=game.item(q,id);k.knifeMode=k.knifeMode==KnifeMode::Normal?KnifeMode::Flying:KnifeMode::Normal;game.log.push_back(actor+" provisionally forces conversion -> "+k.label()+".");finish("convert");return true;
            }
            if(c=="combine"){
                int a,b;if(parts.size()==3){a=resolveItem(actor,parts[1],ItemKind::Bullet);b=resolveItem(actor,parts[2],ItemKind::Bullet);}else{auto ids=firstItems(actor,ItemKind::Bullet,2);a=ids[0];b=ids[1];}if(a==b)return false;begin("combine");game.eraseItem(q,a);game.eraseItem(q,b);Item ap=game.makeItem(ItemKind::Bullet);ap.ammoType=AmmoType::AP;q.inventory.push_back(ap);game.log.push_back(actor+" provisionally forces combine -> "+ap.label()+".");finish("combine");return true;
            }
            if(c=="load"){
                int gid,bid;if(parts.size()==3){gid=resolveItem(actor,parts[1],ItemKind::Gun);bid=resolveItem(actor,parts[2],ItemKind::Bullet);}else{gid=resolveItem(actor,"gun",ItemKind::Gun);bid=resolveItem(actor,"bullet",ItemKind::Bullet);}begin(q.aim&&q.aim->weaponId!=gid?"load_other_gun":"load");AmmoType ammo=game.item(q,bid).ammoType;game.item(q,gid).loaded.push_back(ammo);game.eraseItem(q,bid);game.log.push_back(actor+" provisionally forces load into gun#"+to_string(gid)+".");finish("load");return true;
            }
            if(c=="drop"||c=="symbolic-drop"){
                vector<int> ids;if(parts.size()==1||(parts.size()>1&&(lower(parts[1])=="all"||parts[1]=="*"))){for(const auto& x:q.inventory)ids.push_back(x.id);}else for(size_t i=1;i<parts.size();++i){string s=parts[i];if(!s.empty()&&s[0]=='-')s=s.substr(1);ids.push_back(resolveItem(actor,s));}if(ids.empty())return false;begin("drop");for(int id:ids){Item x=game.item(q,id);game.eraseItem(q,id);game.ground[q.location].push_back(x);}game.log.push_back(actor+" provisionally forces drop.");finish("drop");return true;
            }
            if(c=="pickup"){
                if(game.ground[q.location].empty())return false;
                begin("pickup");for(const auto& x:game.ground[q.location])q.inventory.push_back(x);game.ground[q.location].clear();
                game.log.push_back(actor+" provisionally forces pickup-all.");finish("pickup");return true;
            }
            if(c=="steal"||c=="symbolic-steal"){
                string target,sel;if(c=="steal"){if(parts.size()<2)return false;target=resolvePlayer(parts[1]);sel=parts.size()==3?parts[2]:"";}else{if(parts.size()!=2)return false;string z=parts[1];auto slash=z.find('/');if(slash==string::npos)return false;target=resolvePlayer(z.substr(2,slash-2));sel=z.substr(slash+1);}Player& victim=game.p(target);if(victim.inventory.empty())return false;int id=sel.empty()?victim.inventory.front().id:resolveItem(target,sel);begin("steal");Item x=game.item(victim,id);game.eraseItem(victim,id);q.inventory.push_back(x);game.log.push_back(actor+" provisionally forces steal of "+x.label()+" from "+target+".");finish("steal");return true;
            }
            if(c=="kneel"){
                begin("kneel");q.prayer=1;finish("kneel");return true;
            }
            if(c=="pray"){
                begin("pray");
                game.applyPrayer(q,parts.size()>1?lower(parts[1]):"");
                return true;
            }
            if(c=="cultivate"){
                optional<KnifeMode> reward;if(parts.size()==2)reward=parseKnifeMode(parts[1]);else if(q.cultivationCount==0)reward=KnifeMode::Normal;begin("cultivate");int next=++q.cultivationCount;
                if(next==1){Item k=game.makeItem(ItemKind::Knife);k.knifeMode=reward.value_or(KnifeMode::Normal);q.inventory.push_back(k);}if(next==3)q.hp+=1;
                game.log.push_back(actor+" provisionally forces cultivation #"+to_string(next)+".");finish("cultivate");return true;
            }
            if(c=="knife"||c=="self"){
                string sel=parts.size()==2?parts[1]:"knife/n";int id=resolveItem(actor,sel,ItemKind::Knife,KnifeMode::Normal);(void)id;begin(c);
                if(c=="self"){q.hp-=1;game.log.push_back(actor+" provisionally forces self-attack for 1 HP.");}
                else{auto hit=game.damagePosition(actor,q.location,1);game.log.push_back(actor+" provisionally forces knife position attack; hit ["+join(hit,", ")+"].");}
                finish(c);return true;
            }
            if(c=="suplex"){
                if(none_of(game.players.begin(),game.players.end(),[&](const auto& entry){
                    const auto& t=entry.second;
                    return entry.first!=actor&&t.alive&&t.location==q.location;
                }))return false;
                begin("suplex");bool any=false;for(auto& [n,t]:game.players)if(n!=actor&&t.alive&&t.location==q.location){game.applyStun(t,2);any=true;}if(!any)return false;game.log.push_back(actor+" provisionally forces suplex.");finish("suplex");return true;
            }
            if(c=="pull"){
                string target=parts.size()==2?resolvePlayer(parts[1]):defaultPullTarget(actor);Player& t=game.p(target);begin("pull");t.location=q.location;game.applyStun(t,1);game.log.push_back(actor+" provisionally forces pull of "+target+".");finish("pull");return true;
            }
            if(c=="aim"||c=="aimdoor"||c=="aimwindow"){
                int id;string target,route;if(c=="aim"){
                    if(parts.size()<2)return false;
                    bool firstLoc=true;try{target=resolveLocation(parts[1]);}catch(const CommandError&){firstLoc=false;}
                    size_t extra;if(firstLoc){id=resolveItem(actor,"gun",ItemKind::Gun);extra=2;}else{if(parts.size()<3)return false;id=resolveItem(actor,parts[1]);target=resolveLocation(parts[2]);extra=3;}if(parts.size()>extra){route=lower(parts[extra])=="via"&&parts.size()>extra+1?lower(parts[extra+1]):lower(parts[extra]);}
                }else{if(parts.size()<2)return false;string h=resolveHouse(parts.back());id=parts.size()==3?resolveItem(actor,parts[1],ItemKind::Gun):resolveItem(actor,"gun",ItemKind::Gun);target=(c=="aimdoor"?"@door:":"@window:")+h;}
                begin("aim");Item& w=game.item(q,id);q.aim=Aim{w.kind,w.id,target,route};game.log.push_back(actor+" provisionally forces Aim at "+target+(route.empty()?"":" via "+route)+".");finish("aim");return true;
            }
            if(c=="fire"||c=="throw"){
                int id;if(c=="throw")id=parts.size()==2?resolveItem(actor,parts[1],ItemKind::Knife,KnifeMode::Flying):defaultAimedWeapon(actor);else id=parts.size()>1&&lower(parts[1])!="via"?resolveItem(actor,parts[1]):defaultAimedWeapon(actor);
                Item weapon=game.item(q,id);if(!q.aim||q.aim->weaponId!=id)return false;begin("fire");string target=q.aim->target;
                if(weapon.kind==ItemKind::Knife){auto hit=game.damagePosition(actor,target,1);game.eraseItem(q,id);game.ground[target].push_back(weapon);q.aim.reset();game.log.push_back(actor+" provisionally forces flying-knife fire; hit ["+join(hit,", ")+"].");finish("fire");return true;}
                if(weapon.kind!=ItemKind::Gun)return false;
                Item& gun=game.item(q,id);if(gun.loaded.empty())return false;AmmoType ammo=gun.loaded.front();for(size_t i=2;i<parts.size();++i){try{ammo=parseAmmo(parts[i]);break;}catch(const CommandError&){}}auto it=find(gun.loaded.begin(),gun.loaded.end(),ammo);if(it==gun.loaded.end())return false;gun.loaded.erase(it);
                if(target.rfind("@door:",0)==0){game.doors[target.substr(6)]=DoorState::Destroyed;}
                else if(target.rfind("@window:",0)==0){game.windows[target.substr(8)]=WindowState::Destroyed;}
                else{auto hit=game.damagePosition(actor,target,1);game.log.push_back(actor+" provisionally forces gunfire; hit ["+join(hit,", ")+"].");}
                finish("fire");return true;
            }
        }catch(const exception&){game=start;return false;}
        game=start;return false;
    }

bool Terminal::executeAction(const string& actor,string line){
        lastActionOutcome="unknown";lastActionDetail.clear();
        line=canonicalPunctuation(trim(line));
        if(line.empty()){lastActionOutcome="empty_noop";return false;}
        auto rawParts=split_ws(fieldSeparated(line));
        if(meta(rawParts)){lastActionOutcome="meta_accepted";return false;}
        game.log.setTurn(game.turn);
        game.automaticThirdStrikeResolved=false;
        Game before=game;size_t oldLog=game.log.size();
        ActionCommand command;string c;optional<string> movementTarget;bool phaseViolation=false;bool retainRight=false;
        try {
            command=normalizeAction(line);
            c=command.verb;
            vector<string> parts={c};parts.insert(parts.end(),command.args.begin(),command.args.end());
            ActionCommand baseCommand=command;baseCommand.deliberate=false;

            // Rule legality belongs to the base action. Intent syntax may classify
            // an already-illegal action, but extensions cannot make legality depend
            // on whether cheat/~ was typed.
            if(extensions)if(auto decision=extensions->beforeAction(game,actor,baseCommand)){
                if(decision->status==ExtensionStatus::CommandError)throw CommandError(decision->message);
                if(decision->status==ExtensionStatus::RuleError)throw RuleError(decision->message);
            }

            phaseViolation=game.phase==Phase::Compatibility && c!="compat" && c!="cs" && c!="refuse";
            if(phaseViolation&&!isViolationTolerantVerb(c))
                throw RuleError("This command is unavailable in the active phase and is outside the violation-tolerant instruction set.");

            if((c=="dog"||c=="wake"||c=="suplex"||c=="pickup"||c=="refuse")&&parts.size()!=1)
                throw CommandError(c+" takes no arguments.");
            if(c=="move"){
                if(parts.size()!=2)throw CommandError("Usage: move <location>");
                movementTarget=resolveMovementTarget(actor,parts[1]);
                if(phaseViolation){
                    if(game.canJump(game.p(actor).location,*movementTarget))throw CommandError("This is a jump-only edge; use jump.");
                    string src=game.p(actor).location;game=before;
                    if(src!=*movementTarget)game.recordPositionViolation(actor,command.deliberate?Intent::Deliberate:Intent::Accidental,command.canonical(),src,*movementTarget);
                    else game.recordRevokedViolation(actor,command.deliberate?Intent::Deliberate:Intent::Accidental,command.canonical(),"the violating command produced no self-position change");
                }else if(command.deliberate)game.deliberateMove(actor,*movementTarget);
                else game.ordinaryMove(actor,*movementTarget);
            }
            else if(c=="jump31"){if(parts.size()!=1)throw CommandError("jump31 takes no argument.");game.jump31(actor);}
            else if(c=="jump"){if(parts.size()!=2)throw CommandError("Usage: jump <location>.");game.jump(actor,resolveMovementTarget(actor,parts[1]));}
            else if(c=="fly"){if(parts.size()!=2)throw CommandError("Usage: fly <location>.");game.fly(actor,resolveLocation(parts[1]));}
            else if(c=="open"||c=="close"||c=="lock"){
                if(parts.size()>2)throw CommandError(c+" accepts at most one house.");
                if(parts.size()==1)requireParameterDefaults(actor,"the house");
                string h=parts.size()==2?resolveHouse(parts[1]):adjacentHouse(actor);
                if(c=="open")game.openDoor(actor,h);else if(c=="close")game.closeDoor(actor,h);else game.lockDoor(actor,h);
            }
            else if(c=="dog")game.dog(actor);
            else if(c=="wake")game.wake(actor);
            else if(c=="get"){
                if(parts.size()==1)requireParameterDefaults(actor,"the item kind");
                string x=parts.size()>1?lower(parts[1]):"knife";
                if(!x.empty()&&x[0]=='#')x=x.substr(1);
                const bool knife=x=="knife"||x=="k";
                if(parts.size()>(knife?3u:2u))throw CommandError("Usage: get knife [normal|flying] | get gun | get bullet");
                if(knife){
                    optional<KnifeMode> choice;
                    if(parts.size()==3)choice=parseKnifeMode(parts[2]);
                    else if(game.p(actor).knifeRun>=2)requireParameterDefaults(actor,"normal or flying for the reward knife");
                    game.getKnife(actor,choice);
                }else if(x=="gun"||x=="g")game.getGun(actor);
                else if(x=="bullet"||x=="ammo"||x=="b")game.getBullet(actor);
                else throw CommandError("get supports knife, gun, bullet.");
            }
            else if(c=="convert"){if(parts.size()>2)throw CommandError("Usage: convert [knife]");if(parts.size()==1)requireParameterDefaults(actor,"the knife selector");string selector=parts.size()==2?parts[1]:"knife";game.convertKnife(actor,resolveItem(actor,selector,ItemKind::Knife));}
            else if(c=="combine"){
                int a,b;if(parts.size()==1){requireParameterDefaults(actor,"two ordinary bullet selectors");auto ids=firstItems(actor,ItemKind::Bullet,2,nullopt,AmmoType::Normal);a=ids[0];b=ids[1];}
                else if(parts.size()==3){a=resolveItem(actor,parts[1],ItemKind::Bullet,nullopt,AmmoType::Normal);b=resolveItem(actor,parts[2],ItemKind::Bullet,nullopt,AmmoType::Normal);}
                else throw CommandError("Usage: combine [ordinary-bullet ordinary-bullet]");
                game.combineAP(actor,a,b);
            }
            else if(c=="load"){
                int gid=0,bid=0;
                auto defaultGun=[&](){for(const auto& x:game.p(actor).inventory)if(x.kind==ItemKind::Gun&&x.loaded.size()<2)return x.id;throw RuleError("No carried gun with chamber capacity is available.");};
                if(parts.size()==1){requireParameterDefaults(actor,"the gun and bullet selectors");gid=defaultGun();bid=resolveItem(actor,"bullet",ItemKind::Bullet);}
                else if(parts.size()==2){requireParameterDefaults(actor,"the omitted gun or bullet selector");bool isGun=true;try{gid=resolveItem(actor,parts[1],ItemKind::Gun);}catch(const exception&){isGun=false;}if(isGun)bid=resolveItem(actor,"bullet",ItemKind::Bullet);else{bid=resolveItem(actor,parts[1],ItemKind::Bullet);gid=defaultGun();}}
                else if(parts.size()==3){gid=resolveItem(actor,parts[1],ItemKind::Gun);bid=resolveItem(actor,parts[2],ItemKind::Bullet);}
                else throw CommandError("Usage: load [gun] [bullet]");
                game.loadGun(actor,gid,bid);
            }
            else if(c=="drop"||c=="symbolic-drop"){
                if(parts.size()==1)requireParameterDefaults(actor,"all or explicit item selectors");
                vector<int> ids;bool all=parts.size()==1||(parts.size()>1&&(lower(parts[1])=="all"||parts[1]=="*"));
                if(all&&parts.size()>2)throw CommandError("drop all takes no further selectors.");
                if(all){for(const auto& x:game.p(actor).inventory)ids.push_back(x.id);}else for(size_t i=1;i<parts.size();++i){string t=parts[i];if(!t.empty()&&t[0]=='-')t=t.substr(1);ids.push_back(resolveItem(actor,t));}game.dropItems(actor,ids);
            }
            else if(c=="pickup")game.pickupAll(actor);
            else if(c=="steal"){
                if(parts.size()<2||parts.size()>3)throw CommandError("Usage: steal <player> [item]");
                string target=resolvePlayer(parts[1]);int id;
                if(parts.size()==3)id=resolveItem(target,parts[2]);else{requireParameterDefaults(actor,"the item selector");if(game.p(target).inventory.empty())throw RuleError("Target carries no item.");id=game.p(target).inventory.front().id;}game.steal(actor,target,id);
            }
            else if(c=="symbolic-steal"){
                if(parts.size()!=2)throw CommandError("Symbolic steal: +@B/#12");
                string z=parts[1];auto slash=z.find('/');if(slash==string::npos)throw CommandError("Symbolic steal: +@B/#12");
                string target=resolvePlayer(z.substr(2,slash-2));string it=z.substr(slash+1);
                if(it.empty()){requireParameterDefaults(actor,"the item selector");if(game.p(target).inventory.empty())throw RuleError("Target carries no item.");}
                int id=it.empty()?game.p(target).inventory.front().id:resolveItem(target,it);game.steal(actor,target,id);
            }
            else if(c=="cultivate"){
                optional<KnifeMode> m;if(parts.size()>2)throw CommandError("Usage: cultivate [normal|flying]");if(parts.size()==2)m=parseKnifeMode(parts[1]);else if(game.p(actor).cultivationCount==0){requireParameterDefaults(actor,"normal or flying for first cultivation");m=KnifeMode::Normal;}game.cultivate(actor,m);
            }
            else if(c=="knife"){if(parts.size()>2)throw CommandError("Usage: knife [normal-knife]");if(parts.size()==1)requireParameterDefaults(actor,"the normal-knife selector");string s=parts.size()==2?parts[1]:"knife/n";game.knifeAttack(actor,resolveItem(actor,s,ItemKind::Knife,KnifeMode::Normal));}
            else if(c=="self"){if(parts.size()>2)throw CommandError("Usage: self [normal-knife]");if(parts.size()==1)requireParameterDefaults(actor,"the normal-knife selector");string s=parts.size()==2?parts[1]:"knife/n";game.selfAttack(actor,resolveItem(actor,s,ItemKind::Knife,KnifeMode::Normal));}
            else if(c=="suplex")game.suplex(actor);
            else if(c=="pull"){if(parts.size()>2)throw CommandError("Usage: pull [player]");if(parts.size()==1)requireParameterDefaults(actor,"the target player");string target=parts.size()==2?resolvePlayer(parts[1]):defaultPullTarget(actor);game.pullDown(actor,target);}
            else if(c=="aim"){
                if(parts.size()<2)throw CommandError("Usage: aim [weapon] <location> [via door|window]");
                int id;string targetToken;size_t extra;bool firstIsLocation=true;try{resolveLocation(parts[1]);}catch(const CommandError&){firstIsLocation=false;}
                if(firstIsLocation){requireParameterDefaults(actor,"the weapon selector");targetToken=parts[1];extra=2;try{id=resolveItem(actor,"gun",ItemKind::Gun);}catch(const RuleError&){id=resolveItem(actor,"knife/f",ItemKind::Knife,KnifeMode::Flying);}}
                else{if(parts.size()<3)throw CommandError("Explicit weapon requires a target location.");id=resolveItem(actor,parts[1]);targetToken=parts[2];extra=3;}
                string pen;
                if(parts.size()>extra){
                    if(lower(parts[extra])=="via")++extra;
                    if(parts.size()!=extra+1)throw CommandError("Use exactly one trajectory: via door or via window.");
                    pen=lower(parts[extra]);
                }
                if(!pen.empty()&&pen!="door"&&pen!="window")throw CommandError("Penetration path must be door or window.");
                game.aim(actor,id,resolveLocation(targetToken),pen);
            }
            else if(c=="aimdoor"||c=="aimwindow"){
                if(parts.size()<2||parts.size()>3)throw CommandError("Usage: "+c+" [gun] <house>");
                int gid;string h;if(parts.size()==2){requireParameterDefaults(actor,"the gun selector");gid=resolveItem(actor,"gun",ItemKind::Gun);h=resolveHouse(parts[1]);}else{gid=resolveItem(actor,parts[1],ItemKind::Gun);h=resolveHouse(parts[2]);}game.aimStructure(actor,gid,h,c=="aimdoor"?"door":"window");
            }
            else if(c=="fire"){
                vector<string> args(parts.begin()+1,parts.end());optional<string> route;
                for(size_t i=0;i<args.size();++i)if(lower(args[i])=="via"){
                    if(route||i+1>=args.size())throw CommandError("Use exactly one trajectory: via door or via window.");
                    route=lower(args[i+1]);if(*route!="door"&&*route!="window")throw CommandError("Trajectory must be via door or via window.");
                    args.erase(args.begin()+i,args.begin()+i+2);break;
                }
                if(args.size()>2)throw CommandError("Usage: shoot [gun|flying-knife] [normal|ap] [via door|window]");
                if(args.empty())requireParameterDefaults(actor,"the aimed weapon selector");
                int id=!args.empty()?resolveItem(actor,args[0]):defaultAimedWeapon(actor);const Item& x=game.item(game.p(actor),id);
                if(route){if(x.kind!=ItemKind::Gun)throw RuleError("via door/window is a bullet trajectory, not a flying-knife trajectory.");if(!game.p(actor).aim||game.p(actor).aim->weaponId!=id)throw RuleError("The selected gun has no current Aim.");const auto& target=game.loc(game.p(actor).aim->target);if(target.kind!=LocKind::HouseInside)throw RuleError("via door/window requires an aimed house-interior target.");game.p(actor).aim->penetrate=*route;}
                if(x.kind==ItemKind::Gun){AmmoType a;if(args.size()>=2)a=parseAmmo(args[1]);else{requireParameterDefaults(actor,"the ammunition type");if(x.loaded.empty())throw RuleError("Gun is empty.");a=x.loaded.front();}game.fireGun(actor,id,a);}else if(x.kind==ItemKind::Knife)game.fireKnife(actor,id);else throw RuleError("Only a gun or flying knife can fire.");
            }
            else if(c=="throw"){if(parts.size()>2)throw CommandError("Usage: throw [flying-knife]");if(parts.size()==1)requireParameterDefaults(actor,"the aimed flying-knife selector");int id=parts.size()==2?resolveItem(actor,parts[1],ItemKind::Knife,KnifeMode::Flying):defaultAimedWeapon(actor);game.fireKnife(actor,id);}
            else if(c=="compat"||c=="cs"){
                if(parts.size()==1){requireParameterDefaults(actor,"the compatibility step");parts.push_back(game.compatExpected());}
                if(parts.size()!=2) throw CommandError("Usage: compat small-knife|rush-home|pants|finish");
                if(lower(parts[1])=="off"){
                    game.refuseCompat(actor);
                    retainRight=true;
                }else{
                    game.compatAction(actor,parts[1]);
                }
            }
            else if(c=="refuse"){
                game.refuseCompat(actor);
                retainRight=true;
            }
            else if(extensions&&extensions->handles(c)){
                ExtensionResult result=extensions->execute(game,actor,baseCommand);
                if(result.status==ExtensionStatus::CommandError)throw CommandError(result.message);
                if(result.status==ExtensionStatus::RuleError)throw RuleError(result.message);
                retainRight=result.status==ExtensionStatus::AppliedRetainActionRight;
                if(!result.message.empty())game.log.push_back("extension["+c+"]: "+result.message);
            }
            else if(c=="kneel"){
                if(parts.size()!=1)throw CommandError("Usage: kneel");
                game.kneel(actor);
            }
            else if(c=="pray"){
                string spell=parts.size()>1?lower(parts[1]):"";
                if(parts.size()>2||(!spell.empty()&&spell!="peace"&&spell!="rain"))
                    throw CommandError("Usage: pray [peace|rain]");
                game.pray(actor,spell);
            }
            else throw CommandError("Unknown action: "+parts[0]+". Use 'help'.");

            bool newViolation=game.pendingViolation.active&&!before.pendingViolation.active;
            if(phaseViolation&&c!="move"){
                game.recordProvisionalViolation(actor,command.deliberate?Intent::Deliberate:Intent::Accidental,command.canonical(),before.worldSnapshot(),false,"the operation is unavailable in the active phase");
                newViolation=true;retainRight=false;
            }
            if(game.automaticThirdStrikeResolved){
                if(extensions)extensions->afterAction(game,actor,command,true);
                cout<<"AUTOMATIC THIRD-STRIKE DQ:\n";
                for(size_t i=oldLog;i<game.log.size();++i)if(game.log.isPublic(i))cout<<"  - "<<game.log[i]<<"\n";
                lastActionOutcome="automatic_third_strike_dq";
                lastActionDetail="Administrator DQ review is disabled.";
                return true;
            }
            if(game.pendingDqReview.active){
                if(extensions)extensions->afterAction(game,actor,command,true);
                cout<<"ADMINISTRATOR DQ REVIEW REQUIRED:\n";
                for(size_t i=oldLog;i<game.log.size();++i)if(game.log.isPublic(i))cout<<"  - "<<game.log[i]<<"\n";
                lastActionOutcome="pending_third_strike_dq_review";
                lastActionDetail="V=2 third-strike candidate; administrator must confirm DQ, keep the prior step, or require retry.";
                return true;
            }
            if(command.deliberate&&!newViolation){
                game=before;
                cout<<"REJECTED: cheat/~/teleport cannot manufacture illegality; the same unmarked operation is legal in the current state. Action right retained.\n";
                lastActionOutcome="rejected_marked_legal";
                lastActionDetail="Deliberate marker was attached to an otherwise legal action.";
                return false;
            }

            if(newViolation){
                if(!game.pendingViolation.beforeWorld){
                    game.pendingViolation.beforeWorld=make_shared<WorldSnapshot>(before.worldSnapshot());
                    game.pendingViolation.effectApplied=game.pendingViolation.beforeLocation!=game.pendingViolation.afterLocation;
                    game.pendingViolation.operation=command.canonical();
                }
                cout<<"PROVISIONAL "<<intentName(game.pendingViolation.intent)<<" violation:\n";
                for(size_t i=oldLog;i<game.log.size();++i)if(game.log.isPublic(i))cout<<"  - "<<game.log[i]<<"\n";
                lastActionOutcome="provisional_"+intentName(game.pendingViolation.intent)+"_violation";
                if(extensions)extensions->afterAction(game,actor,command,true);
                return true;
            }
        } catch(const MarkedLegalError& e){
            game=before;lastActionOutcome="rejected_marked_legal";lastActionDetail=e.what();
            cout<<"REJECTED: "<<e.what()<<" Action right retained.\n";return false;
        } catch(const CommandError& e){
            game=before;lastActionOutcome="error_command";lastActionDetail=e.what();
            cout<<"ERROR: "<<e.what()<<"\nState rolled back; action right not consumed.\n";return false;
        } catch(const RuleError& e){
            game=before;
            if(!isViolationTolerantVerb(c)){
                lastActionOutcome="error_rule_out_of_scope";lastActionDetail=e.what();
                cout<<"ERROR: "<<e.what()<<"\nState rolled back; action right not consumed.\n";
                return false;
            }
            Intent intent=command.deliberate?Intent::Deliberate:Intent::Accidental;
            if(c=="move"&&movementTarget&&game.p(actor).location!=*movementTarget)
                game.recordPositionViolation(actor,intent,command.canonical(),game.p(actor).location,*movementTarget,make_shared<WorldSnapshot>(before.worldSnapshot()));
            else if(forceViolationEffect(actor,command))
                game.recordProvisionalViolation(actor,intent,command.canonical(),before.worldSnapshot(),false,e.what());
            else{
                // A failed provisional attempt may already have touched Aim.
                game=before;
                game.recordRevokedViolation(actor,intent,command.canonical(),e.what());
            }
            cout<<(game.automaticThirdStrikeResolved?"AUTOMATIC THIRD-STRIKE DQ":game.pendingDqReview.active?"ADMINISTRATOR DQ REVIEW REQUIRED":"PROVISIONAL "+intentName(intent)+" violation")<<":\n";
            for(size_t i=oldLog;i<game.log.size();++i)if(game.log.isPublic(i))cout<<"  - "<<game.log[i]<<"\n";
            lastActionOutcome=game.automaticThirdStrikeResolved?"automatic_third_strike_dq":game.pendingDqReview.active?"pending_third_strike_dq_review":"provisional_"+intentName(intent)+"_violation";
            lastActionDetail=e.what();
            if(extensions)extensions->afterAction(game,actor,command,true);
            return true;
        } catch(const exception& e){
            game=before;lastActionOutcome="error_internal";lastActionDetail=e.what();
            cout<<"ERROR: "<<e.what()<<"\nState rolled back; action right not consumed.\n";return false;
        }
        cout<<"OK"<<(retainRight?" (action right retained)":"")<<":\n";for(size_t i=oldLog;i<game.log.size();++i)if(game.log.isPublic(i))cout<<"  - "<<game.log[i]<<"\n";
        lastActionOutcome=retainRight?"accepted_action_right_retained":"accepted";
        if(extensions)extensions->afterAction(game,actor,command,false);
        return !retainRight;
    }

} // namespace ot
