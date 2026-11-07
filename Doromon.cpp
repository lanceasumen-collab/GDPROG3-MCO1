#include <iostream>
#include "Doromon.h"
using namespace std;

Doromon::Doromon(string name, double HP, double ATK, double DEF, double INT, double SPD):
name(name), currentHP(HP), ATK(ATK), DEF(DEF), INT(INT), SPD(SPD){}

void Doromon:: Attack(Doromon &target){
    if(target.currentHP > 0){
        if(target.currentHP - max(1.0, 35 * ATK / target.DEF) >=0){
            target.currentHP -= max(1.0, 35 * ATK / target.DEF);
        }
        else{
            target.currentHP = 0;
        }
    }
}

void Doromon::Nothing(){
    currentHP += INT;
    DEF *= 2.0;
}


