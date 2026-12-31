#include <iostream>

#include "include/eda/Core/source_manager.hpp"


int main () {

    eda::SourceManager sm;

    auto id = sm.addVirtualFile(
        "design.v" ,
        "wire a; \n"
        "wire b; \n"
        "assign a= b; \n"



    );

    auto loc = sm.getLocation(id , 25);

    std::cout << "File ID: "
              << id << '\n';

    std::cout << "Filename: "
              << sm.getFilename(id) << '\n';

    std::cout << "Location: "
              << sm.formatLocation(loc) << '\n';

    std::cout << "Line: "
              << sm.getLine(loc) << '\n';

    std::cout << "Column: "
              << sm.getColumn(loc) << '\n';

    std::cout << "Source: "
              << sm.getLineText(id, sm.getLine(loc))
              << '\n';

    return 0;



}