#pragma once
namespace apex {
struct PlayerEngineMix {
    double left=0,right=0;
    void add(double sample,int seat,int players,bool columns){
        if(columns && players>1){
            int seats=(players+1-(seat%2))/2;
            ((seat%2)?right:left)+=sample/seats;
        }else{
            left+=sample/players;
            right+=sample/players;
        }
    }
};
}
