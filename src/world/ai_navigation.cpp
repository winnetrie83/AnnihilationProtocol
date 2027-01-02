#include "commander_ai.hpp"
#include <queue>
#include <limits>
#include <cmath>
namespace Battlefield {
namespace {
float distance(Vec a,Vec b){return std::hypot(a.x-b.x,a.y-b.y);}
}
std::vector<Vec> CommanderAI::route(const World& w,Intel& in,const CombatUnit& u,Vec target,float stop,unsigned tick,bool& complete,bool firingPosition,int targetSite){
    // Infantry require finer door resolution; larger tanks share conservative clearance grids.
    const int spacing=isTank(u.type)?32:16;
    const int radius=std::max(2,int(std::ceil((Physics::anchorExtent(w.collider(u))+1.f)/2.f))*2);
    const int cols=in.width*tile/spacing,rows=in.height*tile/spacing,n=cols*rows;
    const float r=float(radius);
    auto index=[&](Vec p){return std::clamp(int(p.y/spacing),0,rows-1)*cols+std::clamp(int(p.x/spacing),0,cols-1);};
    auto point=[&](int i){return Vec{(i%cols+.5f)*spacing,(i/cols+.5f)*spacing};};
    auto cache=std::find_if(in.navigation.begin(),in.navigation.end(),[&](const Navigation& g){return g.spacing==spacing&&g.radius==radius;});
    if(cache==in.navigation.end()){
        if(in.navigation.size()>=12)in.navigation.erase(in.navigation.begin());
        in.navigation.push_back({spacing,radius,cols,rows,0,{}});
        cache=std::prev(in.navigation.end());
    }
    auto& grid=*cache;
    if(grid.blocked.empty()||tick+1-grid.built>=60){
        grid.built=tick+1;grid.blocked.assign(n,0);
        auto mark=[&](const Physics::Collider& shape){
            const auto p=shape.center;const float reach=Physics::extent(shape)+r;
            for(int y=std::max(0,int((p.y-reach)/spacing));y<=std::min(rows-1,int((p.y+reach)/spacing));++y)
                for(int x=std::max(0,int((p.x-reach)/spacing));x<=std::min(cols-1,int((p.x+reach)/spacing));++x){
                    const int i=y*cols+x;
                    if(!grid.blocked[i]&&Physics::overlaps(Physics::circle(point(i),r),shape))grid.blocked[i]=1;
                }
        };
        // Barriers are static during a match. Keep only the portions the team has explored.
        for(const auto& b:w.mapData().barriers()){
            const auto shape=w.barrierCollider(b);
            for(int y=std::max(0,int((b.y-r)/spacing));y<=std::min(rows-1,int((b.y+b.h+r)/spacing));++y)
                for(int x=std::max(0,int((b.x-r)/spacing));x<=std::min(cols-1,int((b.x+b.w+r)/spacing));++x){
                    const int i=y*cols+x;const auto p=point(i);
                    const Vec nearest{std::clamp(p.x,float(b.x),float(b.x+b.w)),std::clamp(p.y,float(b.y),float(b.y+b.h))};
                    const int tx=std::clamp(int(nearest.x/tile),0,in.width-1),ty=std::clamp(int(nearest.y/tile),0,in.height-1);
                    if(!grid.blocked[i]&&(in.explored[ty*in.width+tx]||in.sees(nearest))&&Physics::overlaps(Physics::circle(p,r),shape))grid.blocked[i]=1;
                }
        }
        for(int i=0;i<int(in.sites.size());++i)if(in.sites[i].known&&in.sites[i].cell.blocks())
            mark(w.objectCollider(in.sites[i].cell,i%in.width,i/in.width));
        for(const auto& other:w.units())if(other.alive()&&other.present()&&other.team==u.team&&(other.unmanned||isDefenseTurret(other.type)))mark(w.collider(other));
        for(const auto& c:in.contacts)if(c.current&&(isDefenseTurret(c.type)||c.unmanned))mark(Physics::circle(c.pos,unitSpec(c.type).radius));
    }
    const int start=index(u.pos);
    auto free=[&](int i){const auto p=point(i);return i==start||(!grid.blocked[i]&&p.x>=r&&p.y>=r&&p.x<=cols*spacing-r&&p.y<=rows*spacing-r);};
    auto lineClear=[&](Vec a,Vec b){
        const int steps=std::max(1,int(std::ceil(distance(a,b)/(spacing*.4f))));
        int last=index(a);
        for(int step=1;step<=steps;++step){
            const float t=float(step)/steps;const int i=index({a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t});
            if(!free(i))return false;
            if(last%cols!=i%cols&&last/cols!=i/cols&&(!free(last/cols*cols+i%cols)||!free(i/cols*cols+last%cols)))return false;
            last=i;
        }
        return true;
    };
    // Empty-space route shortcut. Use the stopping point instead of entering the target collider.
    const float direct=distance(u.pos,target);
    auto firingClear=[&](Vec p){return !firingPosition||w.clearShot(p,target,targetSite);};
    if(direct<=stop&&firingClear(u.pos)){complete=true;return {};}
    const float t=direct>stop?(direct-stop)/direct:0.f;
    Vec end{u.pos.x+(target.x-u.pos.x)*t,u.pos.y+(target.y-u.pos.y)*t};
    if(lineClear(u.pos,end)&&firingClear(end)){complete=true;return {end};}
    std::vector<float> costs(n,std::numeric_limits<float>::infinity());
    std::vector<int> parent(n,-1);
    using Node=std::pair<float,int>;
    std::priority_queue<Node,std::vector<Node>,std::greater<Node>> open;
    auto heuristic=[&](int i){return std::max(0.f,distance(point(i),target)-stop);};
    costs[start]=0;open.push({heuristic(start),start});int best=start;float bestH=heuristic(start);
    int budget=spacing==16?16000:10000;complete=false;
    while(!open.empty()&&budget--){
        auto [priority,i]=open.top();open.pop();
        if(priority>costs[i]+heuristic(i)+.01f)continue;
        float h=heuristic(i);if(h<bestH){best=i;bestH=h;}if(h<=0&&firingClear(i==start?u.pos:point(i))){best=i;complete=true;break;}
        const int x=i%cols,y=i/cols;
        for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx){
            if(!dx&&!dy)continue;
            int xx=x+dx,yy=y+dy;if(xx<0||xx>=cols||yy<0||yy>=rows)continue;
            const int j=yy*cols+xx;if(!free(j))continue;
            if(dx&&dy&&(!free(y*cols+xx)||!free(yy*cols+x)))continue;
            const float cost=costs[i]+spacing*(dx&&dy?1.414214f:1.f);
            if(cost>=costs[j])continue;
            costs[j]=cost;parent[j]=i;open.push({cost+heuristic(j),j});
        }
    }
    std::vector<Vec> raw,path;
    for(int i=best;i!=start&&i>=0;i=parent[i])raw.push_back(point(i));
    std::reverse(raw.begin(),raw.end());
    // Limit shortcut checks to keep long routes cheap. Never smooth across a blocked diagonal.
    Vec from=u.pos;
    for(std::size_t i=0;i<raw.size();){
        std::size_t j=std::min(raw.size()-1,i+15);
        while(j>i&&!lineClear(from,raw[j]))--j;
        from=raw[j];path.push_back(from);i=j+1;
    }
    return path;
}
}
