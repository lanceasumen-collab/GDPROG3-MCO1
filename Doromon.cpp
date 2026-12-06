#include <iostream>
#include "Doromon.h"

Doromon::Doromon(std::string id, std:: string name, int HP, int ATK, int DEF, int INT, int SPD, 
    const std::vector<std::string>& skills): 
id(id), name(name), currentHP(HP), ATK(ATK), DEF(DEF), INT(INT), SPD(SPD), skills(skills){};



