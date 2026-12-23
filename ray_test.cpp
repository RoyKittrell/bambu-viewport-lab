#include "MouseRayPair.hpp"
#include <igl/unproject.h>
#include <chrono>
#include <iostream>
#include <vector>
#include <algorithm>
using namespace Eigen;
struct Input {Matrix4d v,p; Vector4i vp; double x,y;};
using Ray=std::pair<Vector3d,Vector3d>;
__attribute__((noinline)) Ray original(const Input& a) {
    Ray r;
    igl::unproject(Vector3d(a.x,a.y,0),a.v,a.p,a.vp,r.first);
    igl::unproject(Vector3d(a.x,a.y,1),a.v,a.p,a.vp,r.second);
    return r;
}
__attribute__((noinline)) Ray changed(const Input& a) {
    return StudioPerformance::ray_pair(a.v,a.p,a.vp,a.x,a.y);
}
int main(){
    std::vector<Input> inputs;
    double maxerr=0;
    for(int i=0;i<10000;i++){
        Input a{Matrix4d::Identity(),Matrix4d::Identity(),{i%17,i%11,2560,1440},double(i*373%2700),double(i*71%1500)};
        a.v.block<3,3>(0,0)=AngleAxisd(i*.01,Vector3d(1,2,3).normalized()).toRotationMatrix();
        a.v(2,3)=-400;
        a.p(0,0)=.9; a.p(1,1)=1.6;
        if(i%2){a.p(2,2)=-1.002;a.p(2,3)=-2.002;a.p(3,2)=-1;a.p(3,3)=0;}
        else a.p(2,2)=-.002;
        auto x=original(a),y=changed(a);
        if(!x.first.isApprox(y.first,1e-11)||!x.second.isApprox(y.second,1e-11))return 1;
        maxerr=std::max({maxerr,(x.first-y.first).norm(),(x.second-y.second).norm()});
        inputs.push_back(a);
    }
    std::cout<<"10000 rays passed. Max absolute error "<<maxerr<<"\n";
    double sum=0;
    auto run=[&](auto fn){
        auto start=std::chrono::steady_clock::now();
        for(int k=0;k<50;k++)for(auto &a:inputs){auto r=fn(a);sum+=r.first.sum()+r.second.sum();}
        return std::chrono::duration<double,std::nano>(std::chrono::steady_clock::now()-start).count()/500000;
    };
    std::vector<double> orig,perf;
    for(int k=0;k<13;k++){
        if(k%2){perf.push_back(run(changed));orig.push_back(run(original));}
        else{orig.push_back(run(original));perf.push_back(run(changed));}
    }
    for(auto* t:{&orig,&perf}){std::sort(t->begin(),t->end());std::cout<<"median ns/ray "<<(*t)[6]<<"\n";}
    std::cout<<"ratio "<<orig[6]/perf[6]<<" checksum "<<sum<<"\n";
}
