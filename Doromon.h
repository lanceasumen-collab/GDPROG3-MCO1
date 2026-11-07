#pragma once
#include <iostream>



class Doromon{
public:
    std::string name;
    double currentHP, maxHP;
    double ATK, DEF, SPD, INT; //INT stands for intelligence
    //constructor/s
    Doromon(std:: string name, double HP, double ATK, double DEF, double INT, double SPD);

    //function/s
    void Attack(Doromon &target);
    void Nothing();
};
