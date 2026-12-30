#include "ot/game.h"
namespace ot {

Item& Game::getKnife(const string& name,optional<KnifeMode> choice){
    if(choice&&p(name).knifeRun<2)throw CommandError("Choose a knife type only from the third consecutive acquisition.");
    Player& q=beginAction(name,"get_knife");
    Item x=makeItem(ItemKind::Knife);
    x.knifeMode=q.nextKnife(choice);
    q.inventory.push_back(x);
    log.push_back(name+" acquires "+q.inventory.back().label()+".");
    finishAction(q,"get_knife");
    return q.inventory.back();
}

Item& Game::getGun(const string& name){Player& q=beginAction(name,"get_gun");q.inventory.push_back(makeItem(ItemKind::Gun));log.push_back(name+" acquires "+q.inventory.back().label()+".");finishAction(q,"get_gun");return q.inventory.back();}

Item& Game::getBullet(const string& name){Player& q=beginAction(name,"get_bullet");q.inventory.push_back(makeItem(ItemKind::Bullet));log.push_back(name+" acquires "+q.inventory.back().label()+".");finishAction(q,"get_bullet");return q.inventory.back();}

void Game::convertKnife(const string& name,int id){Player& q=beginAction(name,"convert");Item& k=item(q,id);if(k.kind!=ItemKind::Knife)throw RuleError("Target item is not a knife.");k.knifeMode=(k.knifeMode==KnifeMode::Normal?KnifeMode::Flying:KnifeMode::Normal);log.push_back(name+" toggles "+k.label()+".");finishAction(q,"convert");}

Item& Game::combineAP(const string& name,int a,int b){Player& q=beginAction(name,"combine");if(a==b)throw RuleError("Two distinct ordinary bullets are required.");Item x=item(q,a),y=item(q,b);if(x.kind!=ItemKind::Bullet||y.kind!=ItemKind::Bullet||x.ammoType!=AmmoType::Normal||y.ammoType!=AmmoType::Normal)throw RuleError("AP requires two unloaded ordinary bullets.");eraseItem(q,a);eraseItem(q,b);Item ap=makeItem(ItemKind::Bullet);ap.ammoType=AmmoType::AP;q.inventory.push_back(ap);log.push_back(name+" combines two ordinary bullets into "+q.inventory.back().label()+".");finishAction(q,"combine");return q.inventory.back();}

void Game::loadGun(const string& name,int gid,int bid){Player& q=beginAction(name,"load");Item& g=item(q,gid);if(g.kind!=ItemKind::Gun)throw RuleError("First item is not a gun.");Item b=item(q,bid);if(b.kind!=ItemKind::Bullet)throw RuleError("Second item is not an unloaded bullet.");if(g.loaded.size()>=2)throw RuleError("A gun can hold at most two rounds.");if(q.aim&&q.aim->weaponId!=gid)breakAimUnlessCompatible(q,"load_other_gun");
    AmmoType t=b.ammoType;g.loaded.push_back(t);eraseItem(q,bid);log.push_back(name+" loads "+ammoName(t)+" into gun#"+to_string(gid)+".");finishAction(q,"load");}

void Game::dropItems(const string& name,const vector<int>& ids){Player& q=beginAction(name,"drop");if(ids.empty())throw RuleError("Drop requires at least one item.");set<int> uniq(ids.begin(),ids.end());vector<Item> moved;for(int id:uniq)moved.push_back(item(q,id));for(int id:uniq)eraseItem(q,id);auto& pile=ground[q.location];pile.insert(pile.end(),moved.begin(),moved.end());vector<string> l;for(auto& x:moved)l.push_back(x.label());log.push_back(name+" drops ["+join(l,", ")+"].");finishAction(q,"drop");}

void Game::pickupAll(const string& name){Player& q=beginAction(name,"pickup");if(peaceActive())throw RuleError("Peace prevents pickup.");auto& pile=ground[q.location];if(pile.empty())throw RuleError("There are no ground items here.");vector<string> l;for(auto& x:pile){l.push_back(x.label());q.inventory.push_back(x);}pile.clear();log.push_back(name+" picks up all ground items: ["+join(l,", ")+"].");finishAction(q,"pickup");}

void Game::steal(const string& name,const string& target,int id){Player& q=beginAction(name,"steal");Player& t=p(target);requireAlive(t);if(q.location!=t.location)throw RuleError("Steal requires the same position.");Item x=item(t,id);if(t.aim&&t.aim->weaponId==id)t.aim.reset();eraseItem(t,id);q.inventory.push_back(x);log.push_back(name+" steals "+x.label()+" from "+target+".");finishAction(q,"steal");}

void Game::cultivate(const string& name,optional<KnifeMode> reward){Player& q=beginAction(name,"cultivate");bool hasWand=false;for(auto& x:q.inventory)if(x.kind==ItemKind::Wand)hasWand=true;if(!hasWand)throw RuleError("Cultivation requires carrying the wand.");int next=q.cultivationCount+1;if(next==1&&!reward)throw RuleError("First cultivation must choose normal or flying reward knife.");if(next>1&&reward)throw RuleError("Knife-mode choice exists only on the first cultivation.");q.cultivationCount=next;log.push_back(name+" performs cultivation #"+to_string(next)+".");if(next==1){Item k=makeItem(ItemKind::Knife);k.knifeMode=*reward;q.inventory.push_back(k);log.push_back(name+" receives special "+k.label()+".");}if(next==3){q.hp+=1;log.push_back(name+" gains +1 HP from third cultivation.");}finishAction(q,"cultivate");}

} // namespace ot
