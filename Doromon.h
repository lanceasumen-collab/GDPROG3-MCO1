#pragma once
#include <iostream>
#include <string>
#include <vector>


class Doromon{
public:
    std::string id;
    std::string name;
    int currentHP, maxHP;
    int ATK, DEF, SPD, INT; //INT stands for intelligence
    //constructor/s
    Doromon(std::string id, std:: string name, int HP, int ATK, int DEF, int INT, int SPD, 
            const std::vector<std::string>& skills);

    //function/s
    std::vector<std::string> skills;
};
