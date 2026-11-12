#ifndef __AST_H
#define __AST_H

#include <iostream>

namespace AST {
using namespace std;


class Node {
  public:
    Node() {}

    virtual ~Node() {}

    virtual ostream &print(ostream &os) const = 0;
};

class Program {
  public:
    Program() {}
};
}; // namespace AST

#endif
